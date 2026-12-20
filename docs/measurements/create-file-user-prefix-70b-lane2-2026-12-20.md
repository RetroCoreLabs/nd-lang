# CREATE-FILE with a (user) prefix through MON 70B, lane 2 (2026-12-20)

Lane B, for the core / ndmonlib lane. The UE installer (UE-INSTALL-C01) stops in sintranx at
`CREATE-FILE (SYSTEM)UE-CH-LAMU-C00:PROG,0`. The installer gives that command to SINTRAN with MON 70B
(ExecuteCommand). This page measures what real SINTRAN does with the same command text.

Setup:
- real SINTRAN III VSX/500 L on nd100x, base pack ND5000.IMG, private copy;
- probes `tools/image/nd100-probes/CFA.MAC` (text ending `,0`) and `CFB.MAC` (text ending `,5`),
  made from MONPU.MAC, assembled and linked with `tools/image/lane2-nd100.sh`;
- each probe makes one 70B call with A = the address of the text (ending in an apostrophe),
  D=1, T=2, X=3. Then it prints CR LF `000001:`, then ` N` if the call returned to P+1 or ` S` if it
  skipped, then A D T X as they were on return. Then it prints CR LF `BACK` and exits;
- the run: `tools/image/lane2-commands.sh` with `lane2-commands/CFU1.cmds`. The work user is LANE2;
  PCFA:PROG and PCFB:PROG are put on SYSTEM. In the middle, LANE2 logs out and SYSTEM logs in;
- file state from `FILE-STATISTICS (SYSTEM)UE-CH-LAMU-C00:PROG,TERMINAL`, and the file deleted with
  `DELETE-FILE` between cases.

Bytes below are from session.log (od -c). "SP" is a space.

## Results

| Case | User | How | Terminal bytes after the program name | Return | A D T X on return |
|---|---|---|---|---|---|
| 3 | LANE2 | 70B, `,0`, file not there | `\r\n` `000001:` `\r\n` `NOT DIRECTORY ACCESS` `\r\n` then ` N ...` | P+1 (N) | 000017 000001 000002 000003 |
| 1 | SYSTEM | 70B, `,0`, file not there | `\r\n` `000001:` ` N ...` (nothing from SINTRAN) | P+1 (N) | 000017 000001 000002 000003 |
| 2 | SYSTEM | 70B, `,0`, file already there | `\r\n` `000001:` `\r\n` `FILE ALREADY EXISTS` `\r\n` then ` N ...` | P+1 (N) | 000017 000001 000002 000003 |
| 4 | SYSTEM | 70B, `,5`, file not there | `\r\n` `000001:` ` N ...` (nothing from SINTRAN) | P+1 (N) | 000017 000001 000002 000003 |
| 5 | SYSTEM | typed at `@`, `,0` | nothing; the next `@` follows straight away | - | - |

What this shows:
- the 70B call never skips. Success and both errors return to P+1;
- on an error, SINTRAN prints the error text itself on the terminal: CR LF, the text, CR LF;
- D, T and X come back unchanged. A comes back as 000017 in every case. I have not checked whether 17B is the
  address of the text in the probe (A on entry), so it is NOT VALIDATED that A is unchanged;
- the `(SYSTEM)` prefix works from 70B for SYSTEM. For LANE2 it gives `NOT DIRECTORY ACCESS`, and no
  file is made (the FILE-STATISTICS after case 3 printed nothing).

Exact bytes, case 2 (session.log lines 140-146):

```
@PCFA\r\n\r\n000001:\r\nFILE ALREADY EXISTS\r\n N 000017 000001 000002 000003\r\nBACK\r\n\r\n
```

Case 3 (lines 103-109):

```
@(SYSTEM)PCFA\r\n\r\n000001:\r\nNOT DIRECTORY ACCESS\r\n N 000017 000001 000002 000003\r\nBACK\r\n\r\n
```

## The file afterwards

After case 1 (70B, `,0`), and the same after case 5 (typed at `@`):

```
FILE 97 : (PACK-ONE:SYSTEM)UE-CH-LAMU-C00:PROG;1
           
           PUBLIC ACCESS : READ
           FRIEND ACCESS : READ, WRITE, APPEND
           OWN ACCESS : READ, WRITE, APPEND, DIRECTORY
           OPENED 0 TIMES
           CREATED 09.35.32  DECEMBER 16, 1988
           0 PAGES , 0 BYTES IN FILE
```

After case 2, the file is unchanged: the same CREATED time and 0 pages.

After case 4 (`,5`):

```
FILE 97 : (PACK-ONE:SYSTEM)UE-CH-LAMU-C00:PROG;1
           (CONTIGUOUS FILE)
           ...
           5 PAGES , 0 BYTES IN FILE
```

So `,0` makes an indexed file: the second line is blank, with 0 pages and 0 bytes. `,5` makes a contiguous
file of 5 pages and 0 bytes. Typed at `@`, `,0` gives the same file as through 70B.

One more thing seen: `FILE-STATISTICS` on a file that is not there printed nothing at all, and `@`
came straight back. This happened both as LANE2 and as SYSTEM (after DELETE-FILE).
