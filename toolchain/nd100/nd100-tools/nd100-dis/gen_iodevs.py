#!/usr/bin/env python3
"""
gen_iodevs.py - generate iodevs.c from io-devices.json

Reads the canonical I/O device specification (io-devices.json) and emits the
C source for the ND-100 IOX address lookup table used by nd100-dis.

Design goal: each device's register map is defined EXACTLY ONCE (a devtype
register array indexed by offset).  A separate base-address table has one row
per thumbwheel base and points at a devtype.  The runtime lookup computes
base+offset, so a device with N thumbwheel positions costs 1 register array +
N base rows, never N*register_count duplicated rows.

Conflicting base addresses (the same IOX word wired, on different hardware, to
different controllers - e.g. winchester vs hawk) are represented as multiple
base rows sharing the same base value.  iox_lookup() lists ALL matching device
names, so the annotation never silently picks one.

Usage: python3 gen_iodevs.py [io-devices.json] > iodevs.c

Stdlib only, Python 3.
"""

import json
import sys

# Short display prefixes for device types that have no friendly name in
# device_instances.  A thumbwheel index (1-based) is appended when the type
# has more than one base.  device_instances prefixes (RTC1, CON, SMD1, ...)
# override these where present.
SHORT = {
    "rtc": "RTC",
    "terminal": "TERM",
    "paper_tape": "PTR",
    "paper_tape_writer": "PTP",
    "line_printer": "LP",
    "smd": "SMD",
    "winchester": "WIN",
    "hawk": "HAWK",
    "scsi": "SCSI",
    "floppy_dma": "FLP-DMA",
    "floppy_pio": "FLP-PIO",
    "magtape": "MAG",
    "ethernet": "ETH",
    "hdlc": "HDLC",
    "nd500_interface": "ND500IF",
    "nord50": "NORD50",
    "nord50_regs": "N50REG",
    "octobus": "OCTO",
    "memory_parity": "MEMPAR",
    "rack_controller": "RACK",
}


def c_escape(s):
    """Escape a string for a C double-quoted literal, ASCII only."""
    if s is None:
        s = ""
    out = []
    for c in s:
        o = ord(c)
        if c == "\\":
            out.append("\\\\")
        elif c == '"':
            out.append('\\"')
        elif c in ("\n", "\r", "\t"):
            out.append(" ")
        elif o < 32 or o > 126:
            # Non-ASCII / control: replace with '?', tools are late-80s ASCII.
            out.append("?")
        else:
            out.append(c)
    return "".join(out)


def bits_string(reg):
    """Build the compact bit-field summary, e.g. 'b0=IntEna; b3=Ready'."""
    bf = reg.get("bit_fields")
    if not bf:
        return ""
    parts = []
    for f in bf:
        bits = str(f.get("bits", "")).strip()
        name = str(f.get("name", "")).strip()
        if bits == "":
            continue
        parts.append("b%s=%s" % (bits, name))
    return "; ".join(parts)


def octal_str(n):
    """Format an int as octal with a leading zero, like the C source uses."""
    return "0%o" % n


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else "io-devices.json"
    with open(path, "r", encoding="utf-8") as fh:
        spec = json.load(fh)

    device_types = spec["device_types"]
    instances = spec.get("device_instances", [])

    # (type, base_int) -> friendly prefix from device_instances
    inst_name = {}
    for inst in instances:
        rng = inst.get("octal_range", "")
        start = rng.split("-")[0].strip()
        if start == "":
            continue
        base_int = int(start, 8)
        inst_name[(inst["type"], base_int)] = inst["prefix"]

    # Emit device types in a stable order.
    type_order = list(device_types.keys())

    # Build base table rows: (base_int, name, type_key)
    base_rows = []
    for tkey in type_order:
        dt = device_types[tkey]
        bases = dt.get("bases", [])
        multi = len(bases) > 1
        for idx, b in enumerate(bases):
            base_int = int(b, 8)
            name = inst_name.get((tkey, base_int))
            if name is None:
                short = SHORT.get(tkey, tkey.upper())
                name = short + (str(idx + 1) if multi else "")
            base_rows.append((base_int, name, tkey))

    # Sort base table by base address (conflicts become adjacent).
    base_rows.sort(key=lambda r: (r[0], r[1]))

    out = []
    w = out.append

    w("/*")
    w(" * iodevs.c - ND-100 I/O device register lookup table")
    w(" *")
    w(" * GENERATED FILE - do not edit by hand.")
    w(" * Regenerate with:  python3 gen_iodevs.py > iodevs.c")
    w(" * Source of truth:  io-devices.json")
    w(" *")
    w(" * Design: each device type declares its register map ONCE (an array")
    w(" * indexed by IOX offset).  The base table has one row per thumbwheel")
    w(" * base address and points at a device type.  iox_lookup() resolves")
    w(" * base+offset at run time, and lists ALL device types that claim an")
    w(" * address (mutually-exclusive hardware conflicts) instead of silently")
    w(" * picking one.")
    w(" *")
    w(" * All addresses in comments are OCTAL (matching IOX encoding).")
    w(" */")
    w("")
    w('#include "iodevs.h"')
    w("#include <stddef.h>")
    w("#include <stdio.h>")
    w("#include <string.h>")
    w("")

    # --- Per-devtype register arrays ---
    arr_name = {}
    for tkey in type_order:
        dt = device_types[tkey]
        rc = int(dt["register_count"])
        arr = "regs_%s" % tkey
        arr_name[tkey] = arr

        # Place registers at their offset; gaps stay undefined.
        slots = [None] * rc
        for reg in dt.get("registers", []):
            off = int(reg["offset"])
            if 0 <= off < rc:
                slots[off] = reg

        desc = c_escape(dt.get("description", ""))
        w("/* %s - %s (register_count=%d) */" % (tkey, desc, rc))
        w("static const struct iox_reg %s[%d] = {" % (arr, rc))
        for off in range(rc):
            reg = slots[off]
            if reg is None:
                w('\t{ NULL, NULL, NULL }, '
                  '/* off %d: undefined/reserved */' % off)
            else:
                nm = c_escape(reg.get("name", ""))
                di = c_escape(reg.get("direction", ""))
                bt = c_escape(bits_string(reg))
                w('\t{ "%s", "%s", "%s" }, /* off %d */' % (nm, di, bt, off))
        w("};")
        w("")

    # --- Device type table ---
    w("static const struct iox_devtype iox_devtypes[] = {")
    for tkey in type_order:
        dt = device_types[tkey]
        rc = int(dt["register_count"])
        w('\t{ "%s", %d, %s },' % (c_escape(tkey), rc, arr_name[tkey]))
    w("};")
    w("")

    # devtype index lookup for base rows
    type_index = {}
    for i, tkey in enumerate(type_order):
        type_index[tkey] = i

    # --- Base address table (one row per thumbwheel base) ---
    w("/* One row per thumbwheel base.  Rows sharing a base are hardware")
    w(" * conflicts (mutually exclusive controllers). */")
    w("static const struct iox_base iox_bases[] = {")
    for base_int, name, tkey in base_rows:
        ti = type_index[tkey]
        rc = int(device_types[tkey]["register_count"])
        end = base_int + rc - 1
        w('\t{ %s, "%s", &iox_devtypes[%d] }, '
          '/* %s: %s-%s */'
          % (octal_str(base_int), c_escape(name), ti,
             tkey, octal_str(base_int), octal_str(end)))
    w("};")
    w("")
    w("#define IOX_NBASES "
      "(int)(sizeof(iox_bases) / sizeof(iox_bases[0]))")
    w("")

    # --- Lookup ---
    w("/*")
    w(" * Look up an IOX address.  Scans the base table for every base where")
    w(" *   base <= addr < base + register_count")
    w(" * and resolves regs[addr-base].  When more than one device type claims")
    w(" * the address (a hardware conflict), all matching device names are")
    w(" * listed, separated by '/'.  The register name/direction/bits come from")
    w(" * the first matching device that has a DEFINED register at that offset.")
    w(" *")
    w(" * Returns a pointer to a static result (single-threaded tool), or NULL")
    w(" * if no device claims the address.")
    w(" */")
    w("const struct iox_device *")
    w("iox_lookup(int addr)")
    w("{")
    w("\tstatic char namebuf[256];")
    w("\tstatic struct iox_device result;")
    w("\tint i, off, nmatch;")
    w("\tconst struct iox_reg *chosen;")
    w("")
    w("\tnamebuf[0] = '\\0';")
    w("\tchosen = NULL;")
    w("\tnmatch = 0;")
    w("")
    w("\tfor (i = 0; i < IOX_NBASES; i++) {")
    w("\t\tconst struct iox_base *b = &iox_bases[i];")
    w("\t\tconst struct iox_devtype *dt = b->dev;")
    w("\t\tif (addr < b->base || addr >= b->base + dt->register_count)")
    w("\t\t\tcontinue;")
    w("\t\toff = addr - b->base;")
    w("")
    w("\t\t/* Append this device name to the (possibly combined) list. */")
    w("\t\tif (nmatch > 0 &&")
    w("\t\t    strlen(namebuf) + 1 + strlen(b->name) + 1 "
      "< sizeof(namebuf))")
    w("\t\t\t(void)strcat(namebuf, \"/\");")
    w("\t\tif (strlen(namebuf) + strlen(b->name) + 1 < sizeof(namebuf))")
    w("\t\t\t(void)strcat(namebuf, b->name);")
    w("\t\tnmatch++;")
    w("")
    w("\t\t/* Prefer the first match with a defined register at off. */")
    w("\t\tif (chosen == NULL && dt->regs[off].regname != NULL)")
    w("\t\t\tchosen = &dt->regs[off];")
    w("\t}")
    w("")
    w("\tif (nmatch == 0)")
    w("\t\treturn NULL;")
    w("")
    w("\tresult.address = addr;")
    w("\tresult.device = namebuf;")
    w("\tif (chosen != NULL) {")
    w("\t\tresult.regname = chosen->regname;")
    w("\t\tresult.direction = chosen->direction;")
    w("\t\tresult.bits = chosen->bits;")
    w("\t} else {")
    w("\t\t/* Address is inside a device window but that offset is")
    w("\t\t * undefined/reserved in the spec. */")
    w("\t\tresult.regname = \"(undefined register)\";")
    w("\t\tresult.direction = \"\";")
    w("\t\tresult.bits = \"\";")
    w("\t}")
    w("\treturn &result;")
    w("}")
    w("")

    sys.stdout.write("\n".join(out))
    sys.stdout.write("\n")


if __name__ == "__main__":
    main()
