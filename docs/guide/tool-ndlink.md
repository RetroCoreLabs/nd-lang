# ndlink - the ND-500 linker

`ndlink` links ND-500 objects (NRF files and `nd500-as` objects) with the real ND libraries into a SINTRAN `:DOM`
domain file, the file the real ND Linker B01 writes. It does not write ND-100 `:PROG` files and has no ND-100 BRF
reader (`docs/how-it-builds.md` section 4); ND-100 programs are loaded by the real BRF-LINKER
([ND-100 assembly](lang-nd100-asm.md)). Source of the options: the head comment of `src/ndlink/main.c` and its
`usage()`. Design: [ndlink-design.md](../ndlink-design.md).

```text
ndlink [-v] [--language NAME] [--table-segment N] [--file-segment N] [--compress]
       [-m SOURCE.MAP] -o PROGRAM.DOM OBJECT ... [-l LIBRARY.NRF] ...
ndlink [--language NAME] --emit-nrf -o OBJECT.NRF OBJECT.o
ndlink --dump-nrf OBJECT.NRF
```

(`--emit-nrf` and `--dump-nrf` are not in the usage text `ndlink` prints.)

## Examples (run 2026-12-12)

```bash
nd500-as -L -o hello.o hello.s
ndlink -o HELLO.DOM hello.o -l ~/npc-oracle-root/SYSTEM/PLANC-LIB.NRF
# Program: 64B P01   Data: 2340B D01
# PLANC-LIB-F00
# Program: 1326B P01   Data: 2340B D01
# ndlink: HELLO.DOM written, link information C0H bytes
```

Without the library the domain is still written, marked "insufficiently loaded", and the exit status is 2:

```text
1 undefined entries on current domain.
Undefined entries: 1
#UTBY............../pppp.......50B P01
ndlink: NOLIB.DOM written, insufficiently loaded: 1 undefined entries, link information 1BH bytes
```

An `nd500-as` object turned into NRF and linked from that gives the same domain, byte for byte (checked with `cmp`):

```bash
ndlink --emit-nrf -o HELLO.NRF hello.o
ndlink -o HELLO2.DOM HELLO.NRF -l .../PLANC-LIB.NRF
ndlink --dump-nrf HELLO.NRF      # one line per load: D 00000000 BYTES 00 ...
```

Running the domain: [ND-500 assembly](lang-nd500-asm.md), last section.

## Options

| Option | What it does |
|---|---|
| `OBJECT` | an NRF file (the Linker's `LOAD`) or an `nd500-as` object (loaded like one module). The kind is seen from the first four bytes, not the name |
| `-l LIBRARY.NRF` | the Linker's `SPECIAL-LOAD ... LIBRARY`: only the modules that are wanted at that moment. **Order matters**: MON-CALL-LIB-A00 must come before PLANC-LIB for a program with `MONITOR_CALL` |
| `-o FILE` | the domain to write |
| `-m SOURCE.MAP` | the source map for nd500x's debugger, from objects made with `planc -g` |
| `-v` | say for every library module why it was loaded or left out |
| `--language NAME` | the language an `nd500-as` object counts as: ASSEMBLY, FORTRAN, PLANC (default), COBOL, PASCAL, SIMULA, ADA, CORAL, C, BASIC |
| `--table-segment N`, `--file-segment N` | segment numbers 0 to 31 written into the link information. Default 0 and 1, as the real linker under SINTRAN III; under nd500x the real linker writes 2 and 3 |
| `--compress` | write the domain as the Linker's COMPRESS leaves it: no holes, every area on a 2048-byte page |
| `--emit-nrf` | turn one `nd500-as` object into an NRF file |
| `--dump-nrf FILE` | print what an NRF file loads |

The real linker fetches PLANC-LIB by itself through the job file `LINKER-AUTO-PLNC:JOB`; `ndlink` has no job files,
so always name the library with `-l`.

## Exit status

0 the domain is complete; 2 written but with undefined names ("insufficiently loaded"); 1 no domain written.

## Things to know

- The libraries (`PLANC-LIB.NRF`, `MON-CALL-LIB-A00.NRF`, ...) are Norsk Data files, not in this repository
  ([setup-new-machine.md](../setup-new-machine.md) section 3).
- The domain file is large and mostly holes (6301920 bytes for the hello program) unless `--compress` is given.
- Where the real linker departs from its manual: [real-compiler-faults.md](../real-compiler-faults.md) section 5.
- Open linker items: BUGS.md, section "ndlink - what the linker does not do".
