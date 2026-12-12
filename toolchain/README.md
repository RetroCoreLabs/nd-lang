# toolchain - the ND-100 and ND-500 host tools

This folder is NOT under the MIT licence of the rest of nd-lang. Each sub-folder keeps its own
licence:

| Folder | What it is | Licence |
|---|---|---|
| `nd100-as/` | ND-100 assembler `nd100-as`. Written by Anders Magnusson (Ragge) as the ND-100 port of his portable assembler; later changes by Ronny Hansen. Manual: `nd100-tools/docs/as.pdf` (Anders Magnusson), additions: `nd100-tools/docs/nd100-as-additions.md` | BSD 2-Clause, `nd100-as/LICENSE` |
| `nd100-pcc/` | PCC, the portable C compiler, with an ND-100 back end. The ND-100 skeleton (`arch/nd100`, `cc2/cc2.nd100.c`) was written by Anders Magnusson (Ragge); the rest of the ND-100 back end is by Ronny Hansen | BSD and Caldera texts, `nd100-pcc/LICENSE` and each file |
| `nd100-tools/` | `nd100-ld`, `nd100-dump`, `nd100-dis`, `nd100-libc`, `nd100-mkfs`, `nd100-disklabel` (Ronny Hansen) | BSD 3-Clause, `nd100-tools/LICENSE`; `nd100-dis/decode.c` MIT |
| `pcc-nd500/` | ND-500 C compiler (the ACE compiler, 1985-88, derived from AT&T System V), the NDIX Release 3 assembler `nd500-as` and linker `nd500-ld` (1987, Logica), and new ND-500 tools | see `pcc-nd500/LICENSE-NOTES.md` |

Each folder came in with its own history, cleaned of build output and private notes.

## Build

The nd-lang CMake build makes them (`toolchain/CMakeLists.txt`, option `NDLANG_TOOLCHAIN`, on by
default). Each one is copied into the build folder and built there with its own Makefile, so the
source folders stay clean. Results are put under `<build>/toolchain/prefix/bin` and
`<build>/toolchain/prefix/libexec`, and `cmake --install` puts them under the install prefix with
the names they have always had: `nd100-as`, `nd100-ld`, `nd100-dump`, `nd100-dis`,
`nd100-nd-bsd-pcc`, `nd500-as`, `nd500-ld`, `nd500-cc` and the other `nd500-*` tools.
