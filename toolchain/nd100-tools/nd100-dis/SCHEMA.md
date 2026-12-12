# io-devices.json - Schema and Annotation Rules

`io-devices.json` is the single, shareable source of truth for the ND-100
NDBus I/O device register map. It drives:

- the `nd100-dis` disassembler's IOX annotations (via `gen_iodevs.py` ->
  `iodevs.c`), and
- an external Ghidra reverse-engineering plugin.

Every register is defined **exactly once**, as a thumbwheel model: a device
*type* owns one register map, and a list of thumbwheel *base addresses* place
that map at different IOX addresses. To annotate an address you compute
`base + offset` - you never store one row per (base, offset) pair.

All addresses are **OCTAL**.

---

## Top-level structure

```json
{
  "_encoding": "…note describing the octal conventions…",
  "device_types": { "<type_key>": { …device type… }, … },
  "device_instances": [ { …named instance… }, … ]
}
```

### `_encoding` (string)

Human-readable note. States that `bases` are octal strings with a leading `0`,
that register `offset` values are decimal offsets from the base, and names the
source drivers (RetroCore `Emulated.HW/ND/CPU/NDBUS/*.cs`).

### `device_types` (object)

Keyed by a lowercase type id (`"rtc"`, `"smd"`, `"winchester"`, …). Each value:

| Field            | Type    | Meaning |
|------------------|---------|---------|
| `description`    | string  | Human-readable device name. |
| `register_count` | integer | Size of the IOX window = number of offsets `0 .. register_count-1`. **This is the window used for address matching**, even when some offsets are undefined (sparse devices such as `scsi`). |
| `bases`          | array of string | Thumbwheel base addresses, each an **octal** string with a leading `0` (e.g. `"0540"`, `"01540"`, `"0140360"`). One base = one physical placement selectable by the hardware thumbwheel. |
| `notes`          | string (optional) | Provenance / hardware notes (IRQ level, source file:line, thumbwheel mapping). |
| `registers`      | array   | The register map (see below). |

### `registers[]` (array of objects)

One entry per **defined** register. Offsets not present in the array are
undefined/reserved but still inside the window.

| Field          | Type    | Meaning |
|----------------|---------|---------|
| `offset`       | integer | Decimal offset from the base, `0 .. register_count-1`. Unique within a device type. |
| `label_suffix` | string  | Short symbolic tag (e.g. `READ_MEM_ADDR`), for Ghidra label generation. |
| `name`         | string  | Human-readable register name (shown by the disassembler). |
| `direction`    | string  | `"Read"`, `"Write"`, or `"Write/Read"`. |
| `bit_fields`   | array (optional) | Bit-level breakdown; each item `{ "bits": "<n>" or "<lo>-<hi>", "name": "<meaning>" }`. |
| `description`  | string (optional) | Free-form notes; **may contain newlines** - do not emit into single-line C comments. |

Some registers are deliberately marked uncertain (empty enums, stub handlers).
Their `name`/`bit_fields` say so (e.g. `"(Undefined)"`); the generator emits them
verbatim - it does not invent semantics.

### `device_instances` (array of objects)

Descriptive metadata that assigns friendly instance names to specific bases.
**Not** authoritative for which bases exist - `device_types[*].bases` is. Used
only to give a base a nicer display name.

| Field             | Meaning |
|-------------------|---------|
| `type`            | Matching `device_types` key. |
| `prefix`          | Friendly name, e.g. `"SMD1"`, `"CON"`. |
| `unit`            | Human unit label. |
| `base_address_hex`| Base as a hex string (informational). |
| `octal_range`     | `"<start>-<end>"` octal; `<start>` identifies the base. |
| `irq_level`, `ident_octal` | Hardware interrupt level / IDENT code. |

> **Known discrepancy:** some `device_instances` reference bases that are *not*
> in the corresponding `device_types.bases` (e.g. `line_printer` instances
> `LP3..LP6` at `0160-0177`, whereas the authoritative `line_printer.bases` is
> `["0430","0434"]` per `NDBusLinePrinter.cs`). The thumbwheel model and the
> disassembler follow `device_types.bases`; stale instance-only bases are
> ignored. See `DEVICE-BASES.md`.

---

## Octal encoding convention

- `bases`: octal string, leading `0` (`"01540"` = octal 1540 = decimal 864).
- `offset`: **decimal** integer.
- `bit_fields[].bits`: decimal bit number(s), MSB=15 … LSB=0, single (`"3"`) or
  range (`"11-14"`).
- Resolved IOX address = `int(base, 8) + offset`.

---

## Annotation rule (for the disassembler and Ghidra plugin)

To annotate an IOX address **A**:

1. For every `(device_type T, base B)` where `B <= A < B + T.register_count`:
   - compute `off = A - B`;
   - the register is `T.registers` whose `offset == off` (if present).
2. If exactly one device type matches, annotate with that device's instance
   name + register `name` + `direction` + bit summary.
3. If **more than one** device type matches, the address is a hardware
   **conflict** (mutually-exclusive controllers wired to the same base). Do
   **not** silently pick one. List **all** matching instance names, separated
   by `/` (e.g. `WIN1/HAWK1`, `FLP-PIO1/FLP1`, `ND500_1/N50REG1`). For the
   register text, use the first matching device that has a *defined* register
   at `off`; note the meaning may differ between the conflicting devices.
4. If `A` is inside a window but that `off` is undefined/reserved (a gap in a
   sparse device), annotate the device name with `(undefined register)`.

### The 8 known conflict ranges

| Range (octal) | Device A | Device B |
|---------------|----------|----------|
| 500-507   | winchester @ 0500  | hawk @ 0500 |
| 510-517   | winchester @ 0510  | hawk @ 0510 |
| 1560-1567 | floppy_dma @ 01560 | floppy_pio @ 01560 |
| 1570-1577 | floppy_dma @ 01570 | floppy_pio @ 01570 |
| 60-77     | nd500_interface @ 060   | nord50_regs @ 060 |
| 1060-1077 | nd500_interface @ 01060 | nord50_regs @ 01060 |
| 660-677   | nd500_interface @ 0660  | terminal @ 0660 (TERMINAL 35) |
| 670-677   | nd500_interface @ 0660  | terminal @ 0670 (TERMINAL 36) |

See `DEVICE-BASES.md` for the full base map and conflict discussion.

---

## IOX immediate vs. IOXT (disassembler limitation)

The ND-100 **immediate** `IOX` instruction (opcode octal 0164000) carries only
an **11-bit** device address (`0 .. 03777` octal). Devices whose base exceeds
03777 - `ethernet` (0140360…), `scsi` (0144300…), `octobus` (0100400…) - can
only be reached by `IOXT` (address supplied in the T register). The
disassembler therefore cannot annotate a bare `IOX` for those addresses (the T
value is not known at static decode time). They **are** present in the lookup
table and in this JSON, for the Ghidra plugin and any IOXT-aware analysis.

---

## Generation

`iodevs.c` is generated - never hand-edit it:

```sh
python3 gen_iodevs.py io-devices.json > iodevs.c
```

The `Makefile` regenerates it automatically when `io-devices.json` or
`gen_iodevs.py` changes.
