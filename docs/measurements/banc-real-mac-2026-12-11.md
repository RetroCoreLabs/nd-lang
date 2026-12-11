# BANC on the real MAC assembler (2026-12-11)

Question (PLAN.md Q8): nd100-as wrote `banc` as 177200B, the word of `band`; the ND-100 Reference
Manual (ND-06.014.02, pages 240 and 246) says BANC is 177000B. Owner: check real MAC, then fix.

## Measured

Four one-line sources, each `BANC 5`, `BAND 5`, `BORC 5`, `BORA 5`, went through the real MAC
assembler on the oracle (real MAC under SINTRAN on nd100x, `tools/oracle/run-probes-npl.sh` with
`ORACLE_MAC=2`). Each run ended `000000 DIAGNOSTICS`. The BRF files hold the word as two parts,
`177001` then the low byte:

| Source | BRF words | Code word |
|---|---|---|
| `BANC 5` | 177001 000005 | 177005 |
| `BAND 5` | 177001 000205 | 177205 |
| `BORC 5` | 177401 000005 | 177405 |
| `BORA 5` | 177401 000205 | 177605 |

BANC and BAND give different words, so BANC is 177000B, as the manual says. Our own `src/mac`
(table `BANC 0177000`) writes the same four BRF files byte for byte.

## Changed

nd100-as (repository norsk_data, folder `nd100-as`), commit 493b63d: `banc` in `instr.h` is
0177000. New test `tests/test_instr_bop.asm` with the four words above; with the old table it
failed (word 0 was 177205), with the fix all 47 tests pass. The installed copy of nd100-as on the
build machine was not replaced. Our back end does not write `banc`.
