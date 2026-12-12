# pcc-nd500: where the code comes from

This folder holds code of more than one origin. No single licence covers it.

| Part | Origin | Licence text in the files |
|---|---|---|
| `src/compiler/` (cc1, cc2, common, driver, preprocessor) | The ACE C compiler, ACE Associated Computer Experts bv, 1985-1988, derived from the AT&T UNIX System V portable C compiler, with Logica changes for NDIX | "Copyright reserved" notice by ACE; no open licence |
| `src/nd500-as/`, `src/nd500-ld/` | The NDIX assembler and linker, NDIX Release 3 (1987), Logica (sccs markers in the files) | none |
| The other tools (`nd500-dis`, `nd500-dump`, `nd500-gentest`, `nd500-opcodes`, `nd500-splitseg`, `nd500-symorder`, `nd500-mkfs`, `nd500-mkproto`), `src/lib/`, `src/include/`, `tests/`, `examples/` | Ronny Hansen; `nd500-mkfs`, `nd500-mkproto`, `nd500-splitseg`, `nd500-symorder` are ports of NDIX/UCB tools of the same name, as their comments say | MIT unless the file says otherwise |

The ACE compiler and the NDIX tools are carried here so the ND-500 toolchain can be built. They
are 1980s code from companies that no longer sell it; no written permission from the owners has
been obtained.
