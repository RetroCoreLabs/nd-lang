# ND-100 NDBus I/O Device Base Addresses

Complete thumbwheel base-address map for every ND-100 NDBus controller, extracted
from the RetroCore emulator drivers
(`Emulated.HW/ND/CPU/NDBUS/*.cs`). Each controller has a fixed register map at
offsets `0 .. register_count-1` relative to a base IOX address; the base is chosen
by a hardware **thumbwheel** switch from the list below.

All addresses are **OCTAL**. `bases` in `io-devices-full.json` are stored as octal
strings with a leading `0`.

- **Device types:** 20 (21 NDBUS classes minus `NDBusMaster`, the bus arbiter, which
  is not an addressable IOX device; `NDBusDeviceBase` is the abstract base class).
- **Distinct base addresses:** 95 (52 of them are terminal groups).

---

## Device -> thumbwheel bases -> address range

| Device type | Description | register_count | Thumbwheel bases (octal) | IOX address range(s) (octal) | Source (file:line) |
|-------------|-------------|:--------------:|--------------------------|------------------------------|--------------------|
| rtc | Real-Time Clock | 4 | 010, 014, 020 | 010-013; 014-017; 020-023 | NDBusRTC.cs:168-182 |
| terminal | Terminal / Async Serial Line | 8 | 52 groups (see below) | see below | NDBusTerminal.cs:342-410 |
| paper_tape | Paper Tape Reader | 4 | 0400, 0404 | 400-403; 404-407 | NDBusPapertapeReader.cs:169,177 |
| paper_tape_writer | Paper Tape Punch (Writer) | 4 | 0410, 0414 | 410-413; 414-417 | NDBusPaperTapeWriter.cs:132,140 |
| line_printer | Line Printer | 4 | 0430, 0434 | 430-433; 434-437 | NDBusLinePrinter.cs:206,214 |
| smd | SMD / ECC Disk Controller (ND632) | 8 | 01540, 01550, 0540, 0550 | 1540-1547; 1550-1557; 540-547; 550-557 | NDBusDiscControllerSMD.cs:669-695 |
| winchester | Winchester (ST506) ND-3041 / ND-3038 | 8 | 0500, 0510 | 500-507; 510-517 | NDBusDiscControllerWinchester.cs:230,239 |
| hawk | Hawk 10MB Disk Controller | 8 | 0500, 0510 | 500-507; 510-517 | NDBusDiscControllerHawk.cs:247,258 |
| scsi | SCSI Disk Controller (NCR 5386) ND-3201..3207 | 62 (sparse; window 63) | 0144300, 0144400, 0144500, 0144600 | 144300-144376; 144400-144476; 144500-144576; 144600-144676 | NDBusDiscControllerSCSI.cs:649-681 |
| floppy_dma | Floppy DMA Controller | 8 | 01560, 01570 | 1560-1567; 1570-1577 | NDBusFloppyDMA.cs:355,361 |
| floppy_pio | Floppy PIO Controller | 8 | 01560, 01570 | 1560-1567; 1570-1577 | NDBusFloppyPIO.cs:401,407 |
| magtape | Magnetic Tape Controller (ND-3020) | 8 (4 defined) | 0520, 0530 | 520-527; 530-537 | NDBusMagTape.cs:62,70 |
| ethernet | Ethernet II Controller (PCB 3094) | 4 | 0140360, 0140364, 0140370, 0140374 | 140360-140363; 140364-140367; 140370-140373; 140374-140377 | NDBusEthernetII.cs:493-520 |
| hdlc | HDLC / MegaLink (PCB 3015 / 3023) | 16 | 01640, 01660, 01700, 01720, 01740 | 1640-1657; 1660-1677; 1700-1717; 1720-1737; 1740-1757 | NDBusHDLC.cs:237-253 |
| nd500_interface | ND-500 Interface | 16 | 060, 01060, 0660, 0760, 0560 | 60-77; 1060-1077; 660-677; 760-777; 560-577 | NDBusND500IF.cs:879-897 |
| nord50 | NORD-50/1 Registers | 4 | 030 | 030-033 | NDBusNord50.cs:34 |
| nord50_regs | NORD-50/n Registers | 16 | 060, 01060 | 60-77; 1060-1077 | NDBusNord50Regs.cs:36,41 |
| octobus | Octobus Controller (PCB 3109 / 3096) | 8 | 0100400, 0100410, 0100420, 0100430 | 100400-100407; 100410-100417; 100420-100427; 100430-100437 | NDBusOctobus.cs:1000-1030 |
| memory_parity | Memory Parity Option (NORD-10 N-12 / N-42) | 4 | 04 | 4-7 | NDBusMemoryParity.cs:61 |
| rack_controller | Rack Controller (boot device stub) | 4 | 0 | 0-3 | NDBusRackController.cs:59 |

### Terminal groups (52 bases, window 8 each)

Source: `NDBusTerminal.cs` `DeviceDefinitions[]` (lines 342-410). Base `0300` = CONSOLE TERMINAL 1.

| Terminals | Bases (octal) |
|-----------|---------------|
| 1-8   | 0300, 0310, 0320, 0330, 0340, 0350, 0360, 0370 |
| 9-16  | 01300, 01310, 01320, 01330, 01340, 01350, 01360, 01370 |
| 17-24 | 0200, 0210, 0220, 0230, 0240, 0250, 0260, 0270 |
| 25-32 | 01200, 01210, 01220, 01230, 01240, 01250, 01260, 01270 |
| 33-36 | 0640, 0650, 0660, 0670 |
| 37-44 | 01100, 01110, 01120, 01130, 01140, 01150, 01160, 01170 |
| 45-48 | 01400, 01410, 01420, 01430 |
| 49-52 | 01500, 01510, 01520, 01530 |

---

## Base address OVERLAPS / CONFLICTS

The following base addresses are used by **more than one device type**. On real
hardware these are **mutually exclusive** (a given IOX address is wired to exactly
one physical controller by the backplane / thumbwheel settings). The disassembler
must therefore treat these addresses as **ambiguous** and either pick a default
decode or annotate all candidates.

There are **8 conflicting base ranges**:

| Address range (octal) | Device A | Device B | Notes |
|-----------------------|----------|----------|-------|
| 500-507 | winchester @ 0500 | hawk @ 0500 | Two disk-controller families share the same IOX base; status bit 15 (winchester=always 0) vs the Hawk 10MB controller distinguishes them at runtime, not at address level. |
| 510-517 | winchester @ 0510 | hawk @ 0510 | Same as above (thumbwheel 1). |
| 1560-1567 | floppy_dma @ 01560 | floppy_pio @ 01560 | Same floppy slot, two controller variants (DMA vs programmed-I/O). |
| 1570-1577 | floppy_dma @ 01570 | floppy_pio @ 01570 | Same as above (thumbwheel 1). |
| 60-77 | nd500_interface @ 060 | nord50_regs @ 060 | ND-500 interface #1 shares the base with the NORD-50/n register block. |
| 1060-1077 | nd500_interface @ 01060 | nord50_regs @ 01060 | ND-500 interface #2 shares the base with NORD-50/n (thumbwheel 1). |
| 660-667 | nd500_interface @ 0660 | terminal @ 0660 (TERMINAL 35) | ND-500 interface #3 (660-677) overlaps terminal group 35. |
| 670-677 | nd500_interface @ 0660 | terminal @ 0670 (TERMINAL 36) | ND-500 interface #3 (660-677, 16 words) also covers terminal group 36's window. |

### Notes on near-misses (NOT conflicts, but adjacent)

- `rack_controller` (0-3) and `memory_parity` (4-7) are adjacent but do not overlap.
  Note `rack_controller` sits at IOX base 0 (a stub used during boot).
- `nord50` (030-033) is distinct from `rtc` third unit (020-023).
- `nd500_interface` and `nord50_regs` are the **same** IOX address family (60-77 /
  1060-1077); this reflects that the NORD-50 register block and the ND-500 interface
  occupy historically overlapping address space and are never present together.

---

## Uncertain / stub devices

These have no documented register semantics in the driver (empty enums or stub
Read/Write handlers). Their register offsets are marked `UNCERTAIN` in
`io-devices-full.json`:

- **nord50** (030-033) - empty enum; Read always returns 0, Write logs only.
- **nord50_regs** (60-77 / 1060-1077) - empty enum; Read returns 0, Write logs only.
- **magtape** - only offsets 0-3 defined; offsets 4-7 within the 8-word window are
  undefined; Read/Write are stubs.
- **rack_controller** - offset 0 streams a boot command string; only status bit 3
  (OK/ready) is defined.
- **ethernet** offset 0 (READ_DATA) - purpose flagged UNKNOWN in the driver source.
- **hdlc** offset 4 - enum named `WRITE_CharacterLength` but physically decoded as a
  READ (even offset); the source comment itself questions this.

---

*Generated from RetroCore drivers under
`Emulated.HW/ND/CPU/NDBUS/`. See `io-devices-full.json` for full per-register bit
fields.*
