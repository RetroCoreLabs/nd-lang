# LOAD-BINARY and PLACE-BINARY of a :BPUN that ends inside its block (2026-12-14)

Question: four :BPUN files of the test root stopped in sintranx with "LOAD-BINARY: not done: a :BPUN that
ends inside its block" (blocker P6 of `test-system-layout-2026-12-13.md`, row "LOAD-BINARY: not done"). What
does SINTRAN III do with a file whose block is shorter than its word count, or that has no checksum word?

Lane 2 is SINTRAN III VSX/500 L on nd100x with its emulated ND-5000 (`tools/image/lane2-commands.sh`, a
private copy of the pack, terminal 1, user LANE2), command file `tools/image/lane2-commands/BPUNSHORT.cmds`.
Every step that may start a program is followed by ESCAPE. Done by an AI session; no real ND hardware.

## 1. The four files of the test root

Read from `ARCHIVE/SYSTEM-2026-12-09` of the test root, the way ndmonlib's `mon_binary.c` reads a :BPUN:

| file | bytes | preamble start | block address | word count | words in the file |
|---|---|---|---|---|---|
| CONFIGURATIO-C08 | 1536 | 0 | 0 | 55314B (23244) | 550 |
| INSTRUCTION-B | 46566 | 0 | 0 | 54731B (23001) | 22041 |
| MEMTOF-2326A | 2612 | 66000B | 66000B | 2000B (1024) | 64 |
| RONNY | 88064 | 0 | 0 | 150000B (53248) | 43814 |

None of them has the words its block head promises; none has a checksum word.

## 2. Probes

Made as the probes of `load-place-goto-2026-12-10.md` section 1 (five words that print one letter and end:
`SAA <letter>`, `SAT 1`, `MON 2`, `MON 0`, `MON 0`; the preamble `pre(start)` of that page), with the file cut short:

| file | preamble start | block | word count | in the file |
|---|---|---|---|---|
| LBA | 100B | 100B | 5 | the five words of `A`, checksum, action word (a whole file) |
| LBP | 300B | 300B | 5 | the five words of `P`, whole |
| LBT | 300B | 100B | 20B | the five words of `Y`, then the end |
| LBO | 100B | 100B | 20B | the five words of `O`, one byte more, then the end |
| LBK | 100B | 100B | 5 | the five words of `K`, no checksum |
| LBW | 100B | 100B | 5 | the first three words of `W` (no `MON 0`) |

## 3. What lane 2 printed

`END OF FILE` is framed as every other END OF FILE: an empty line, the text, an empty line, `@`.

| typed | printed | then |
|---|---|---|
| `PLACE-BINARY LBA`, `PLACE-BINARY LBP`, `GOTO-USER 100` | `A` | |
| `LOAD-BINARY LBT` | `END OF FILE` | nothing ran |
| `GOTO-USER`, empty answer | `Y` | ran from 100B (the GOTO-USER before), not from LBT's start 300B (LBP's `P`) |
| `GOTO-USER 100` | `Y` | LBT's words are in memory |
| `PLACE-BINARY LBA`, `LOAD-BINARY LBO`, `GOTO-USER 100` | `END OF FILE`, then `O` | |
| `PLACE-BINARY LBA`, `LOAD-BINARY LBK`, `GOTO-USER 100` | `END OF FILE`, then `K` | |
| `PLACE-BINARY LBA`, `LOAD-BINARY LBW`, `GOTO-USER 100` | `END OF FILE`, then `W` | 103B-104B kept LBA's `MON 0` |
| `PLACE-BINARY LBA`, `PLACE-BINARY LBT`, `GOTO-USER 100` | `END OF FILE`, then `Y` | |
| `LOAD-BINARY CONFIGURATIO-C08`, `INSTRUCTION-B`, `MEMTOF-2326A`, `RONNY` | `END OF FILE` each | nothing ran |

So: the words read before the file ended are placed, the words after them keep what was there, nothing is
started, and GOTO-USER's default stays what it was. S3CP stores the preamble start in 144330B at 071035B,
before the block is read (L07 carve, `load-place-goto-2026-12-10.md`); why the default measured here is the
old one was not read in the code.

## 4. Built

ndmonlib f6014f1 (`mon_binary.c`): END OF FILE, the words read placed, no start, GOTO-USER's default kept.
Test `test_command_line` `binary_short_block` (the four probes LBT, LBO, LBK, LBW).
