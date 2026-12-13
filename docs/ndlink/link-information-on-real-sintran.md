# Does real SINTRAN need the link information of a domain file?

Measured 2026-10-12, while `ndlink` wrote no link information. It writes it since later that
day (`link-information-format.md`); the answer below stands, and `LIB:DOM` of section 3 is
what `ndlink` wrote THEN.

**Answer: no.** The ND-500 monitor of a real SINTRAN III placed and ran a domain file whose
link information area is empty (size field 0), with the same output as the real linker's
domain of the same program. Four files were tried on one boot, and ours alone on a second
boot with a fresh pack. All ran.

What "real" means here: the SINTRAN III, the ND-500 monitor, the swapper and the control
store are the real ND software, read from an SMD pack. The machine under them is emulated
(`nd100x` as the ND-100, with an ND-5000 CPU on the octobus). No real iron was used.

## 1. The question

`ndlink` writes domain files (`:DOM`) that are the same as the ND Linker B01's in every byte
except the link information: `ndlink` leaves the area empty and writes 0 in its size field
(`measurements.md`, section 9; BUGS.md, ndlink N14). Such domains run under `nd500x`, but
`nd500x` loads the domain file itself and is not SINTRAN. Does the real monitor read the link
information when it places and runs a domain?

## 2. What the manual says

ND Linker User Guide and Reference Manual, ND-860289-2-EN, line numbers of the Markdown copy
in the NDInsight repository (`Reference-Manuals`):

- line 3862, CLOSE: "The relevant parts of the symbol table are written to the link
  information area on the file."
- lines 3917-3919, COMPRESS: parameter 2 is "Include debug information (Yes,No)", parameter 3
  is "Include link information (Yes,No)", both optional, default Yes. So the linker itself
  can make a domain file without link information.
- lines 6372-6376, SAVE-ENTRIES: it selects "the entries that should be saved in the link
  information area", and "The APPEND and LINK commands can only reach entries which are
  saved."
- lines 8865-8870, the header table: LB "Lower bound of LINK info area within SEG file" and
  SZ "Size of LINK info area". The table gives the addresses 0324 and 0330; in the files
  measured here the two fields are at D0H and D4H (320B and 324B). That difference was not
  looked into.
- lines 11085-11086, glossary: the link information is a "Table in a domain or segment file
  containing symbols and their corresponding values."
- line 11132, glossary, segment file: "The file also contains information needed by the
  operating system when the segment is placed. The file can also contain link information and
  debug information." The link information is named apart from what the operating system
  needs.

The manual never says in so many words that the monitor does not read the area. That is why
it was measured.

## 3. The four files

All four are the same program, `tests/oracle/traps/TRAP2.PLNC`. It prints three lines.

| Name | What it is | sha256, first 12 digits |
|---|---|---|
| `LIA:DOM` | the real linker's domain: `oracle-out/TRAP2/TRAP2.DOM`, left by `tools/oracle/planc500-oracle.sh` (PLANC-500 G, ND Linker B01, under `nd500x`). Link information of D7H bytes. | `7060720af6c5` |
| `LIB:DOM` | ours: `build/src/ndtools/ndlink/ndlink -o LIB.DOM oracle-out/TRAP2/TRAP2.NRF -l ~/ND500USERS/SYSTEM/PLANC-LIB.NRF`. Size field 0, area all zero. | `9b9c72793d4c` |
| `LIC:DOM` | `LIA` with only the size field (D4H-D7H) set to 0. The area keeps its bytes. | `e4a90f36cac3` |
| `LID:DOM` | `LIA` with the area (202000H-2020EEH) set to zero. The size field keeps D7H. | `865cd6980a2a` |

Each file is 6301868 bytes.

`cmp -l LIA.DOM LIB.DOM` gives 150 bytes that differ: the byte at D7H (the last byte of the
size field, D7H against 00H) and 149 bytes between 202000H and 2020E8H (the area, with the
left-over bytes after the end of the list that section 9 of `measurements.md` describes).
Nothing else differs. The field in front, the lower bound of the area at D0H, is 00202000H in
both.

`LIC` differs from `LIA` in 1 byte and from `LIB` in 149. `LID` differs from `LIA` in 149.

## 4. The machine

- Emulator: `~/repos/nd100x/build/bin/nd100x`, version `1.0.22 (git 04fa61a-dirty, built
  2026-10-12 02:24:38)`. Started as
  `nd100x --pipe --boot=smd --config mine.ini`, keyboard from a fifo, screen to a file, no
  telnet port, under `timeout`.
- Configuration `mine.ini`: the repository's `ND5000.ini` with the pack name changed to my
  copy, the floppy name changed to my copy, the SCSI controller section taken out and the
  `telnet` line taken out. What is left: `cpu = 100`, one SMD controller with the pack as
  unit 0, the floppy controller, terminals 5 to 11, `[mfbus]` with `size = 8` and
  `base_page = 04100B`, one memory part of 4096 pages, the octobus controller, and one
  ND-5000 CPU in slot 1 at station 070B.
- Pack: a fresh copy of `~/repos/nd100x/ND5000.IMG` for each boot (sha256 of the original
  starts `07d6065c3b80`). The original was only read.
- What the pack says about itself at boot: `SINTRAN III - VSX/500 L`, generated 16 December
  1988, CPU TYPE 110; the monitor: `ND-500/5000 MONITOR  Version J04 88. 6.16 / 88. 8.17`.
- Users on the pack (`ndtool -u`): SYSTEM, FLOPPY-USER, UTILITY, BPUN-FILES, SCRATCH, RT,
  DOMAIN-USER, RONNY, TEST. The pack's own ND-500 programs (`PLANC-500-G00:DOM`, `HELLO:DOM`,
  `PHELLO:DOM` and others) lie on SYSTEM; DOMAIN-USER holds `CONVERT-DOM-A03:DOM`.
- Files in: `ndtool --put LIA.DOM "SYSTEM/LIA:DOM" pack.IMG`, the same for the other three,
  before the boot. Nothing was done to `DESCRIPTION-FILE:DESC`. A new-format `:DOM` file needs
  no row there: the monitor finds it by file name (`LIST-DOMAIN` below shows it as a file).
- `ndtool` wrote each file with all its pages (3078 pages each; the real linker's own files
  on the pack have holes) and raised the user's page count to fit. After the four files
  SYSTEM had 0 free pages. It did not get in the way.

The session was driven one command at a time, each one sent when the prompt of the one
before had come back and the screen had stood still for two seconds.

## 5. First boot: all four files on SYSTEM

Logged in as SYSTEM (ESCAPE, `SYSTEM`, empty password). The screen text below is whole,
with empty lines taken out.

```
@ND-500
ND-500/5000 MONITOR  Version J04 88. 6.16 / 88. 8.17
ND-5000: DEFINE-SWAP-FILE SWAP-FILE:DATA
ND-500(0) error:      Swap file already defined
ND-5000: PLACE-DOMAIN PHELLO
> Loading Control Store
> Loading Swapper
> Allocating memory - 7342B pages
ND-5000: RUN
HELLO FROM PLANC!
ND-5000: PLACE-DOMAIN LIA
ND-5000: RUN
START AFTER   2147483647
ADD4 -2147483648
ADD2       -32768
ND-5000: PLACE-DOMAIN LIB
ND-5000: RUN
START AFTER   2147483647
ADD4 -2147483648
ADD2       -32768
ND-5000: PLACE-DOMAIN LIC
ND-5000: RUN
START AFTER   2147483647
ADD4 -2147483648
ADD2       -32768
ND-5000: PLACE-DOMAIN LID
ND-5000: RUN
START AFTER   2147483647
ADD4 -2147483648
ADD2       -32768
```

`PHELLO` is a domain that was on the pack already; it shows the lane works before any of our
files is touched. `Swap file already defined` is not a fault: on this pack the definition is
there after a cold start.

The three lines are the same as `oracle-out/TRAP2/output.txt` from `nd500x`.

Is the file named in PLACE-DOMAIN the one that is run? The monitor says so:

```
ND-5000: LIST-DOMAIN LI
FILE 54 : (PACK-ONE:SYSTEM)LINKER-B01:DOM;1
FILE 88 : (PACK-ONE:SYSTEM)LIA:DOM;1
FILE 89 : (PACK-ONE:SYSTEM)LIB:DOM;1
FILE 90 : (PACK-ONE:SYSTEM)LIC:DOM;1
FILE 91 : (PACK-ONE:SYSTEM)LID:DOM;1
ND-5000: PLACE-DOMAIN LIX
NO SUCH DOMAIN
ND-5000: PLACE-DOMAIN LIB
ND-5000: LIST-ACTIVE-SEGMENTS 1
Process no.:    1 : (SYSTEM)TERMINAL-1
Process seg:   Phys seg:   34B: (SYSTEM)TERMINAL-1
Instr.seg  1B: Phys seg:   35B: (PACK-ONE:SYSTEM)LIB:DOM
Data  seg  1B: Phys seg:   36B: (PACK-ONE:SYSTEM)LIB:DOM
ND-5000: EXIT
@ND LIB
START AFTER   2147483647
ADD4 -2147483648
ADD2       -32768
@ND LIA
START AFTER   2147483647
ADD4 -2147483648
ADD2       -32768
@LOGOUT
```

`DOMAIN-STATUS LIA` and `DOMAIN-STATUS LIB` both printed nothing.

After the emulator was stopped the four files were taken off the pack again with `ndtool -x`
and compared with what was put in: all four unchanged. The monitor wrote nothing into them.

## 6. Second boot: only ours, on DOMAIN-USER

A fresh copy of the pack with one file added, `ndtool --put LIB.DOM "DOMAIN-USER/LIB:DOM"`.
No domain made by the real linker from this program is on that pack, so nothing else could
have been run in its place. Logged in as SYSTEM.

```
@ND-500
ND-500/5000 MONITOR  Version J04 88. 6.16 / 88. 8.17
ND-5000: PLACE-DOMAIN (DOMAIN-USER)LIB
> Loading Control Store
> Loading Swapper
> Allocating memory - 7342B pages
ND-5000: LIST-ACTIVE-SEGMENTS 1
Process no.:    1 : (SYSTEM)TERMINAL-1
Process seg:   Phys seg:   12B: (SYSTEM)TERMINAL-1
Instr.seg  1B: Phys seg:   13B: (PACK-ONE:DOMAIN-USER)LIB:DOM
Data  seg  1B: Phys seg:   14B: (PACK-ONE:DOMAIN-USER)LIB:DOM
ND-5000: RUN
START AFTER   2147483647
ADD4 -2147483648
ADD2       -32768
ND-5000: EXIT
@LOGOUT
```

## 7. The answer, and how far it reaches

**Not needed.** Placing (`PLACE-DOMAIN`), running (`RUN`) and the one-line form (`@ND name`)
all work on a domain file with size 0 and an empty area. The two variants show the same from
both sides: the size field alone set to 0 (`LIC`) runs, and the area alone set to zero with
the size kept (`LID`) runs.

What this was measured on, and no further:

- one program, with one slave segment (number 1) inside the domain file and no link to a
  free segment file (`:SEG`). A domain that links to a segment file was not tried;
- SINTRAN III VSX/500 L with monitor J04 on an emulated ND-100 and ND-5000. Other SINTRAN
  versions and the older ND-500 on the 3022 interface were not tried;
- placing and running only. The monitor's debugger commands (`DEBUGGER`, `LOOK-AT-PROGRAM`
  with names) were not tried, and neither were the linker's own `APPEND` and `LINK` on a
  domain of ours - the manual says those two do read the link information (line 6376).

Nothing is needed from the owner for this question.

## 8. How to do it again

The helper scripts and both run directories (the pack copies, the configuration, the whole
screen text in `session.log`) are in `~/npc-linkinfo`:

```
~/npc-linkinfo/mkpack.sh RUNDIR USER     fresh pack copy, the four files put under USER
~/npc-linkinfo/start.sh  RUNDIR [SECS]   start nd100x there, write its two PIDs to files
~/npc-linkinfo/say.sh    RUNDIR TEXT REGEX [SECS]   type one line, wait, print the new text
~/npc-linkinfo/stop.sh   RUNDIR          stop those two PIDs, by PID
```

One boot with all eight place-and-run steps took about three minutes.
