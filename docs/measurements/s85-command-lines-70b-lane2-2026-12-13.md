# S85 command lines through 70B from an ND-100 program, lane 2 (2026-12-13)

What was run: SINTRAN III VSX/500 L on nd100x (lane 2), `tools/image/lane2-nd100.sh` with the real FMAC-1408D
and BRF-LINKER-C01 of the base pack, logged in as SYSTEM on terminal 1, a fresh copy of the base pack for
each run. Run by an AI session; no real ND hardware.

Why: the sintranx B2 sweep (sintranx BUGS S85) stopped programs that give these lines through 70B. The @
prompt results are in [s85-command-lines-at-prompt-lane2-2026-12-13.md](s85-command-lines-at-prompt-lane2-2026-12-13.md);
this page is the 70B answer, and why probe MOYA printed nothing there.

Every probe uses the MONNC call form: A the address of the text ending with an apostrophe, D T X loaded 1 2 3.
Each case prints CR LF, the case number, `:`, what SINTRAN printed, ` N` (back at P+1) or ` S` (skip), and A D T
X after the call. In every case below the return was P+1 and A D T X came back as loaded (A the text address).

## 1. Why MOYA printed nothing

Case 07, `LIST-FILES MOY`, does not come back from 70B until a key is typed. While it waits, nothing the program
printed reaches the screen, not even the echo of the program name typed at `@`. ESCAPE then prints
`USER BREAK AT 2176B` and the waiting output is lost. That is why the probe looked dead from its first case.

| Probe | Texts | No key typed | One RETURN typed during the run |
|---|---|---|---|
| MOYL | WHO-IS-ON, `LIST-FILES MOY`, WHO-IS-ON | no `@` in 30 s; ESCAPE: `USER BREAK AT 2176B` | the files listed, then case 3, `@` |
| MOYN | WHO-IS-ON, `LIST-FILES MOY,`, WHO-IS-ON | no `@` in 30 s; ESCAPE: `USER BREAK AT 2176B` | the files listed, then case 3, `@` |
| MOYH | the nine MOYA texts, MOYA layout | no `@` in 40 s, as MOYA | - |
| MOYI | MOYA cases 01-03 only | all three back, `@` | - |

With the RETURN typed, everything printed before the listing was missing from the screen (the program
name, case 1 and its WHO-IS-ON lines). The listing then appeared, followed by the cases after it. What
LIST-FILES waits for, and where the earlier output goes, is NOT measured.

MOYA was changed: case 07 is now `CC LIST-FILES MOY` (CC prints nothing). Its `)FILL` after `MON 0` is needed:
without it MAC gives 28 diagnostics (literals out of reach, probes MOYF and MOYG).

## 2. MOYA (changed), one run

```
000001: N 000062 000001 000002 000003       TER-MOD N N N N              nothing printed
000002: N 000073 000001 000002 000003       TER-MOD N N N                nothing printed
000003: N 000103 000001 000002 000003       CREATE-FILE XMSG-IN-L:OUTP 0 nothing printed
000004:
FILE ALREADY EXISTS
 N 000123 000001 000002 000003              CREATE-FILE XMSG-IN-L:OUTP 0 (again)
000005: N 000143 000001 000002 000003       COPY-FILE "MOYB:SYMB" MOYA:MAC
000006: N 000164 000001 000002 000003       COPY-FILE MOYB:SYMB MOYA:MAC (onto the file now there)
000007: N 000204 000001 000002 000003       CC LIST-FILES MOY
000010:
NO SUCH FILE NAME
 N 000216 000001 000002 000003              SET-TEMPORARY-FILE (SYSTEM)TEMP-FILE-36D:TEMP
000011: N 000246 000001 000002 000003       SET-TEMPORARY-FILE "(SYSTEM)TEMP-FILE-36D:TEMP"
```

The pack afterwards (ndtool -t): `(SYSTEM)XMSG-IN-L:OUTP;1` 0 pages, `(SYSTEM)MOYB:SYMB;1` 4463 bytes (the size
of MOYA:MAC), `(SYSTEM)TEMP-FILE-36D:TEMP;1` 0 pages.

## 3. Short probes (each with WHO-IS-ON before and after the line)

| Probe | Line | Printed | Pack afterwards |
|---|---|---|---|
| MOYC | `TER-MOD N N N N` | nothing | - |
| MOYD | `CREATE-FILE XMSG-IN-L:OUTP 0`, twice | nothing; then CR LF `FILE ALREADY EXISTS` CR LF | XMSG-IN-L:OUTP;1, 0 pages |
| MOYE | `SET-TEMPORARY-FILE "(SYSTEM)TEMP-FILE-36D:TEMP"` | nothing | TEMP-FILE-36D:TEMP;1, 0 pages |
| MOYM | `SET-TEMPORARY-FILE (SYSTEM)TEMP-FILE-36D:TEMP` | CR LF `NO SUCH FILE NAME` CR LF | - |
| (MOYJ) | `COPY-FILE "MOYB:SYMB" MOYA:MAC` with no MOYA:MAC | CR LF `"MOYA:MAC"` CR LF `NO SUCH FILE NAME` CR LF | - |

## 4. Seen, and not measured

- From 70B as at the @ prompt: a space separates the TERMINAL-MODE answers as a comma does, and a fourth answer
  `N` gives no message. Whether the terminal mode changed was NOT measured; ndmonlib keeps the three-answer rule.
- From 70B, CREATE-FILE takes a space before the page count, and a `-` in the name.
- SET-TEMPORARY-FILE from 70B makes a new quoted file. What "temporary" then does (the manual: the contents are
  deleted when the file is closed after it was opened for read) was NOT measured. ndmonlib has no temporary mark
  in its file layer, and MON 233B SetTemporaryFile is an empty stub, so the command is not built.
- LIST-FILES from 70B: what it waits for (section 1).
- Probe files: `tools/image/nd100-probes/MOYA.MAC`, `MOYC`, `MOYD`, `MOYE`, `MOYI`, `MOYL`, `MOYM`, `MOYN`.
  MOYF, MOYG, MOYH, MOYJ, MOYK were one-off variants and are not kept. MOYJ was MOYE with the COPY-FILE line,
  and MOYK the same without quotes, which gave the same answer.
