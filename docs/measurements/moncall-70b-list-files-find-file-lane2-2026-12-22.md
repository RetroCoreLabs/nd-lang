# 70B LIST-FILES as FIND-FILE gives it, lane 2 (2026-12-22)

MON lane low. Why: under sintranx, FIND-FILE's call #54 is ND-100 70B with the text `LIST-FILE ()GREP,,'`
(A, the text address, D 21B, T 65B, X 22B). ndmonlib stopped it by name: "LIST-FILES from an ND-100 program
without an output file (SINTRAN III waits for the terminal): not measured". That wait was measured for
`LIST-FILES MOY` and `LIST-FILES MOY,` (probes MOYL, MOYN, [s85-command-lines-70b-lane2-2026-12-13.md](s85-command-lines-70b-lane2-2026-12-13.md)).

## How it was run

`tools/image/lane2-nd100.sh` with the real FMAC-1408D and BRF-LINKER-C01, SYSTEM on terminal 1, a fresh copy
of the base pack, probe `tools/image/nd100-probes/M70LF.MAC` (the MONNC call form: A the text ending with an
apostrophe, D T X loaded 1 2 3). No key was typed while it ran. Run by an AI session; no real ND hardware.

| Case | Text | What SINTRAN printed | Return |
|---|---|---|---|
| 01 | `WHO-IS-ON` | the WHO-IS-ON lines | P+1, A D T X as loaded |
| 02 | `LIST-FILE ()GREP,,` | nothing (no GREP file on SYSTEM) | P+1 at once, A D T X as loaded |
| 03 | `WHO-IS-ON` | the WHO-IS-ON lines | P+1 |
| 04 | `LIST-FILE ()M70LF,,` | `FILE 92 : (PACK-ONE:SYSTEM)M70LF:MAC;1`, `FILE 97 : (PACK-ONE:SYSTEM)M70LF:BRF;1`, one line each, nothing before the first | P+1 at once, A D T X as loaded |

So the three-field form, with the output file and the third field empty, lists to the terminal at once, as
`LIST-FILES MOY,TERMINAL` did (MOYP). The empty user part `()` listed the logged-in user's own files. The
two-field form `LIST-FILES MOY,` waited for a key (MOYN). Why the two differ was not followed.

## Built

ndmonlib `list_files_from_program`: three fields with the second and third empty list to the terminal; a
leading `()` is the own user in that form only. Every other form without an output file still stops by name.
`()` at the @ prompt was not measured.
