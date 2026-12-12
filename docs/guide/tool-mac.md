# mac - the ND-100 MAC assembler

`mac` assembles MAC text (the output of `npl`, or MAC written by hand) for the ND-100. Its BRF objects are equal to
the real MAC's: 622 of 622 on 2026-12-12 (README "Status", test `mac_brf`, sources in `tests/npl/probes`). The code
and its history come from the TSS repository. Source of the options: `usage()` in `src/mac/src/main.c`.

```text
mac [options] file.symb [file.symb ...]
```

Several input files are assembled one after the other, as one text.

## Examples (run 2026-12-12)

`s.mac`, made by `npl --map=s.map s.npl s.mac` from

```text
SUBR S
INTEGER V
S: A:=5; V:=A
*MON 0
RBUS
```

```bash
mac -B S.BRF -L s.lst -u s.mac                     # BRF object + address listing
mac -b s.bpun -e S -S s.srcmap -n s.npl s.map s.mac  # boot tape, starting at S, source map in NPL lines
```

The listing `s.lst` (`-L`):

```text
source           addr    emitted words (octal)   ...  symbol   statement
s.mac:2          000000  000000                       V        =*;0
s.mac:3          000001                               S        =*
s.mac:4          000001  170405                                SAA    5
s.mac:5          000002  044376                                LDA    V
s.mac:6          000003  153000                                MON    0
```

The source map `s.srcmap` (`-S` with `-n`) names NPL lines: `s.npl:3 -> 000001`. `mac` prints `000000 DIAGNOSTICS`
at the end of each run; with `-u` also `no undefined symbols` or the list.

## Options

| Option | What it does |
|---|---|
| `-B FILE` | the BRF object, the relocatable output of the real MAC ([npl/brf-output.md](../npl/brf-output.md)). Look at it with [brfdump](tool-brf.md) |
| `-b FILE` | a bootable BPUN paper tape, for `nd100x --boot=bpun --image=FILE` |
| `-e ENTRY` | the start address of the BPUN tape: an octal number or a symbol name |
| `-o FILE` | the assembled image in MACIMG form |
| `-L FILE` | an address listing, one row per source line (not a feature of the real MAC) |
| `-S FILE` | a source map for the nd100x debugger: `file:line -> address` in octal |
| `-n NPL MAP` | with `-S`: give MAC lines as lines of the NPL source `NPL`, by the line map `npl` wrote |
| `-l FILE` | the symbol list, in `)LIST` form |
| `-m MARK` | set a library mark; may be repeated (`-m CDC -m N10`) |
| `-d NAME=VAL` | define a symbol; VAL is octal |
| `-u` | report symbols still undefined at the end |
| `-c FILE` | a CDC-disc overlay image; needs an overlay build that defines OVDK/VORS/RQR/VOR (for NORD TSS) |
| `-p FILE` | the fast punch device: `)8DUMP` punches a TSS distribution tape into FILE |
| `--grammar` | the permanent symbols and `)` commands as JSON, for editor colouring; assembles nothing |

`mac --help` prints the usage and exits 2. The usage text of `-c` points at `docs/TSS-ARCHITECTURE.md`, which is not in
this repository (it belongs to the TSS repository).

## Running what it makes

`nd100x --boot=bpun --image=s.bpun` loads the tape and starts it. There is no operating system under it: a `MON`
call does not stop the machine. Measured 2026-12-12: the example above, which ends in `MON 0`, was still running
after 10 seconds (54 million instructions) and had to be stopped. Use the debugger (F5 in VS Code,
[debugger](tool-debugger.md)) to look at such a program. Loading a `mac -B` object with the BRF-LINKER under SINTRAN
was not tried for this guide.

The MAC language itself: [MAC guide](lang-mac.md).
