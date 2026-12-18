# 50B OpenFile of a name whose directory is not entered (2026-12-18)

Why: in test-system rounds 27 and 28, IN-CONV-XX-A03, IN-LINK-XX-B01 and IN-NLL-XX-H02 stopped by name at 50B
(P=104160B) of `(211229:F)IN-` (211224, 210319) type INIT, access code 3: ndmonlib looks the directory up in the
entered list (4b7732e) and had no answer for one that is not there. Round 26 had answered 056B, from before that
lookup. Just before the 50B, the same programs call 256B FullFileName of the name, which already answers 026B
(measured earlier, probe MONFF).

Lane 2: SINTRAN III VSX/500 L on nd100x, as SYSTEM. Probe `tools/image/nd100-probes/MNDIR.MAC`, run with
`tools/image/lane2-nd100.sh` (MAC: 0 diagnostics). Per row 50B with X the name, A the type, T the access code;
on a skip the file is closed again.

| Row | Name, type, access | Answer |
|---|---|---|
| a | `(211229:F)IN-` INIT, 3 (the IN-* call) | P+1, A 026B |
| b | the same, 1 | P+1, 026B |
| c | the same, 0 | P+1, 026B |
| d | `(NOSUCH:SYSTEM)SINTRAN` DATA, 1 | P+1, 026B |
| e | `(211229:SYSTEM)SINTRAN` DATA, 1 | P+1, 026B |
| f | `"(211229:F)NEWX"` DATA, 2 (a new name in quotes) | P+1, 026B |
| g | `SINTRAN` DATA, 1 (the control) | skip, file 101B |

026B is DIRECTORY NOT ENTERED. The user part does not matter (F, SYSTEM), nor the access code, nor whether the
name would make a new file. A short name of more than one entered directory (027B) was not measured.

Built: ndmonlib 530e297, 40d0782, 51f06cb and 1f91e3c (test `test_nd100_50B_directory_not_entered` failed first; ctest 54 of 54).
The file layer's lookup is unchanged; `mon_translate_path_directory_error` (new, in `mon_path.c`) tells the 50B
handler which directory answer refused the name, and the handler gives 026B for it. The earlier test that wanted
a stop for `(NODIR:TESTUSER)F` now wants 026B. The place in the file layer is for lane B to confirm.
