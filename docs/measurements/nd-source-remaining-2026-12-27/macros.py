#!/usr/bin/env python3
"""macros.py - the build-file macros of class 3 (account.py MACROS and CNV), read in the L07 image at every use.

  python3 -I macros.py --result RESULT.json --account ACCOUNT.json --src <NDInsight>/SINTRAN/NPL-SOURCE/NPL
                       --symdir <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/L07
                       --carve <NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500

Per use: the unit's listing (the NDInsight file the unit is) has the macro line "*NAME ARG" with its L07 address; the
words ND's build wrote for it run to the next listing line's address (kernel-match.listing_rows, the same reading as
listing_line_words). The listing's address is moved to L07's by the nearest label before it (l07_distance). The words
are read in the carved image of the result group whose L07 range holds the address;
an image with only 000000 there is counted as not read (the group is compared in an image that does not hold this
code: placement). Per macro: uses, the words account.py put in class 3 under that name, the lengths seen, and per
word position either the one word every use has, or how a varying word follows ARG: ARG's L07 value plus one
constant; a P-relative literal cell holding ARG's value plus one constant; or at least one word per ARG (the same
ARG gives the same word at every use). A macro is "readable" when every use has one length and,
at the uses read, every word is the same or follows ARG in one of these ways."""
import argparse
import importlib.util
import json
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


acc = load(os.path.join(HERE, "account.py"), "account")
places = load(os.path.join(HERE, "places.py"), "places")   # its shifts module holds the word decoder
km, place = acc.km, acc.place
# "*NAME ARG" or "*LABEL, NAME" (the CNV form: *NNC05,   CNVBYADR, L07 MP-P2-N500)
MACRO_LINE = re.compile(r"^\*(?:[0-9A-Z]+,\s*)?([0-9A-Z]+)\s*([^%\s]*)")


def is_macro(name):
    return name in acc.MACROS or name.startswith(acc.CNV)


# a label on a listing line: "NAME:" (NPL) or "*NAME," (MAC text)
LABEL = re.compile(r"^\*?([0-9A-Z]+)\s*[:,]")


def listing_lines(path):
    """The lines of an NDInsight listing file, parity bit off (as kernel-match.listing_line_words reads them)."""
    return ["".join(chr(ord(c) & 0x7F) for c in raw.rstrip("\r"))
            for raw in open(path, "rb").read().decode("latin-1").split("\n")]


def l07_distance(rows, i, values):
    """L07 address minus listing address at row I: from the nearest label at or before row I that has an L07 value.
    The listing's addresses are not always L07's: L07 MP-P2-N500 NNC05 is 133066 (l07-kallsyms 0xB636), the listing
    prints 132666, 200 lower. None when no label before row I has a value."""
    for j in range(i, -1, -1):
        m = LABEL.match(rows[j][1])
        if m:
            nm = m.group(1)
            v = values.get(nm, values.get(km.canon5(nm)))
            if v is not None:
                return (v - rows[j][0]) & 0xFFFF
    return None


def uses_in_listing(path, values):
    """[(name, arg, L07 address or None, words written or None)] of every macro line of a listing (no quote before
    the address); the length is the next row's address minus its own, None when the listing jumps back; the L07
    address is the listing's plus l07_distance."""
    rows = km.listing_rows(listing_lines(path))
    out = []
    for i, (addr, text, quoted) in enumerate(rows):
        m = MACRO_LINE.match(text)
        if quoted or not m or not is_macro(m.group(1)):
            continue
        nxt = rows[i + 1][0] if i + 1 < len(rows) else None
        d = l07_distance(rows, i, values)
        out.append((m.group(1), m.group(2), None if d is None else (addr + d) & 0xFFFF,
                    nxt - addr if nxt is not None and nxt >= addr else None))
    return out


def image_of(groups, addr):
    """The image key of the result group whose L07 range [from, from + words) holds ADDR, or None."""
    for g in groups:
        lo = int(g["from"], 8)
        if g.get("image") and lo <= addr < lo + g["words"]:
            return g["image"]
    return None


def prel_target(w, a, decode):
    """The address a P-relative word W at A points at (low 8 bits signed), or None when the decoder shows no "*"."""
    if "*" not in decode(w, a):
        return None
    return (a + (w & 0o377) - (0o400 if w & 0o200 else 0)) & 0xFFFF


def position(pos, read, values, images, decode):
    """(text, explained) for word POS of the uses READ."""
    vals = [u[4][pos] for u in read]
    if len(set(vals)) == 1:
        return "%06o %s at every use" % (vals[0], decode(vals[0], read[0][2] + pos)), True
    withv = [u for u in read if u[1] in values]
    if len(withv) == len(read):
        # ARG's value, shifted left 0..7 bits (a field of the instruction: LDATX's displacement is bits 3-5), plus c
        for sh in range(8):
            deltas = {(u[4][pos] - (values[u[1]] << sh)) & 0xFFFF for u in withv}
            if len(deltas) == 1 and len({u[1] for u in withv}) > 1:
                return "operand: (ARG value << %d) + %06o at all %d uses (%s)" % (
                    sh, deltas.pop(), len(read), decode(vals[0], read[0][2] + pos)), True
        cells = set()
        for u in withv:
            t = prel_target(u[4][pos], u[2] + pos, decode)
            c = None if t is None or (u[4][pos] >> 8) != (vals[0] >> 8) else images[u[5]].get(t)
            cells.add(None if c is None else (c - values[u[1]]) & 0xFFFF)
        if len(cells) == 1 and None not in cells and len({u[1] for u in withv}) > 1:
            return "operand: P-relative literal cell holding ARG value + %o at all %d uses (%s)" % (
                cells.pop(), len(read), decode(vals[0], read[0][2] + pos)), True
    # a P-relative reference (same operation and mode) to a literal cell with one value at every use
    held = set()
    for u in read:
        t = prel_target(u[4][pos], u[2] + pos, decode)
        held.add(None if t is None or (u[4][pos] >> 8) != (vals[0] >> 8) else images[u[5]].get(t))
    if len(held) == 1 and None not in held:
        v = held.pop()
        return "literal cell holding %06o at every use (L07 list names with that value: %s), its place varies (%s)" % (
            v, " ".join(sorted(n for n, x in values.items() if x == v))[:80] or "none",
            decode(vals[0], read[0][2] + pos)), True
    byarg = {}
    for u in read:
        byarg.setdefault(u[1], set()).add(u[4][pos])
    if all(len(v) == 1 for v in byarg.values()):
        return "one word per ARG: %s" % ", ".join("%s %06o %s" % (k, next(iter(v)), decode(next(iter(v)), 0))
                                                   for k, v in sorted(byarg.items())), True
    return "varies, not explained by ARG: %s" % "; ".join(
        "%s %06o %s" % (u[1], u[4][pos], decode(u[4][pos], u[2] + pos)) for u in read[:4]), False


def main():
    ap = argparse.ArgumentParser()
    for a in ("result", "account", "src", "symdir", "carve"):
        ap.add_argument("--" + a, required=True)
    o = ap.parse_args()
    values = place.version_values(km, o.symdir)
    images = km.load_images(o.carve)
    decode = places.shifts.decoder(os.path.abspath(os.path.join(o.carve, "..", "..", "..")))
    words = {}
    for u in json.load(open(o.account))["units"].values():
        for w in u["words"]:
            if w[0].startswith("3"):
                for nm in w[1].replace(" (pool)", "").split():
                    words[nm] = words.get(nm, 0) + 1
    seen = {}   # {name: [(unit, arg, address, length, [image words] or None, image key)]}
    for r in json.load(open(o.result)):
        groups = r["rounds"][-1]["groups"] if r.get("rounds") else []
        for nm, arg, addr, n in uses_in_listing(os.path.join(o.src, r["file"]), values):
            key = image_of(groups, addr) if addr is not None else None
            ws = [images[key].get(addr + k) for k in range(n)] if key and n is not None else None
            if ws is not None and (None in ws or not any(ws)):
                ws = None
            seen.setdefault(nm, []).append((r["unit"], arg, addr, n, ws, key))
    for nm in sorted(seen, key=lambda k: -len(seen[k])):
        us = seen[nm]
        read = [u for u in us if u[4] is not None]
        lens = sorted({u[3] for u in us if u[3] is not None})
        print("%s: %d uses in %d units (%s), %d class-3 words, %d uses read in an image, lengths %s, ARGs %s" % (
            nm, len(us), len({u[0] for u in us}), " ".join(sorted({u[0] for u in us})), words.get(nm, 0), len(read),
            lens, " ".join(sorted({u[1] for u in us}))))
        ok = len(lens) == 1 and bool(read)
        for pos in range(lens[0] if len(lens) == 1 and read else 0):
            text, good = position(pos, read, values, images, decode)
            ok = ok and good
            print("    word %d: %s" % (pos, text))
        print("    readable: %s (%d of %d uses read; the others: no L07 label before the line, no result group at "
              "the address, or 000000 in that group's image)" % ("yes" if ok else "no", len(read), len(us)))
        for u in us:
            print("    %s *%s %s at %06o (%s, ARG value %s): %s" % (
                u[0], nm, u[1], u[2] or 0, u[5], "%06o" % values[u[1]] if u[1] in values else "none",
                " ".join("%06o" % w for w in u[4]) if u[4] else "not read"))


if __name__ == "__main__":
    main()
