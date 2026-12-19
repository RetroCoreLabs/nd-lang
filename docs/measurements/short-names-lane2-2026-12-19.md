# Short directory, user and file names in COPY-FILE, DELETE-FILE and LIST-FILES, on lane 2 (2026-12-19)

Who and where: MON lane 2, for sintranx BUGS S115 (lane B: `COPY-FILE UE-INSTALL-C:PROG (210518:FL-US)UE-INSTALL:PROG`
answered DIRECTORY NOT ENTERED under ndmonlib). Lane 2 = SINTRAN III VSX/500 L on nd100x with its ND-5000, a private
copy of the lane-2 pack (`ND5000.IMG`), user SYSTEM at the console, typed with `tools/image/lane2-commands.sh`
(`ND_WORK_USER=SYSTEM`).

The pack has one directory, PACK-ONE, and the users SYSTEM, FLOPPY-USER (0 pages reserved), UTILITY, BPUN-FILES,
SCRATCH, RT, DOMAIN-USER, RONNY and TEST. Files used: (SYSTEM)HELLO:C, (UTILITY)LINKAGE-LOAD-H02:UTIL,
(DOMAIN-USER)CONVERT-DOM-A03:DOM, (RONNY)TEST:SYMB.

## 1. COPY-FILE (run 1)

Each line is `COPY-FILE <destination> <source>`. "Nothing" means SINTRAN printed nothing and gave `@` again.

| Typed | Printed |
|---|---|
| `"Q1:DATA" (PACK-ONE:UT)LINKAGE-LOAD-H02:UTIL` | nothing |
| `"Q2:DATA" (PACK:UTILITY)LINKAGE-L:UTIL` | nothing |
| `"Q3:DATA" (P:U)LINK` | `"(P:U)LINK"` NO SUCH FILE NAME |
| `"Q4:DATA" (D-U)CONVERT` | `"(D-U)CONVERT"` NO SUCH FILE NAME |
| `"Q5:DATA" (S)HELLO:C` | `"(S)HELLO:C"` AMBIGUOUS USER NAME |
| `"Q6:DATA" (SY)HELLO:C` | nothing |
| `"Q7:DATA" (R)TEST:SYMB` | `"(R)TEST:SYMB"` AMBIGUOUS USER NAME |
| `"Q8:DATA" (RO)TEST` | `"(RO)TEST"` NOT READ ACCESS |
| `"Q9:DATA" (PACK-T:SYSTEM)HELLO:C` | `"(PACK-T:SYSTEM)HELLO:C"` DIRECTORY NOT ENTERED |
| `"Q10:DATA" (FL-US)X` | `"(FL-US)X"` NO SPACE IN DEFAULT DIRECTORIES |
| `"(PACK-ONE:RO)Q11:DATA" (SY)HELLO:C` | `"(PACK-ONE:RO)Q11:DATA"` NOT DIRECTORY ACCESS |
| `"Q13:DATA" (P-O:SYSTEM)HELLO:C` | nothing |
| `"Q14:DATA" (:SY)HELLO:C` | nothing |
| `"Q15:DATA" (T)X` | `"(T)X"` NO SUCH FILE NAME |
| `"Q16:DATA" (SYSTEM-X)HELLO:C` | `"(SYSTEM-X)HELLO:C"` NO SUCH USER NAME IN MAIN DIRECTORY |
| `"Q17:DATA" (PACK-ONE-X:SYSTEM)HELLO:C` | `"(PACK-ONE-X:SYSTEM)HELLO:C"` DIRECTORY NOT ENTERED |
| `"Q18:DATA" (U-T)LINK` | `"(U-T)LINK"` NO SUCH USER NAME IN MAIN DIRECTORY |
| `(RO)TE (SY)HELLO:C` | `"(RO)TE"` NOT WRITE ACCESS |
| `"(S)Q19:DATA" HELLO:C` | `"(S)Q19:DATA"` AMBIGUOUS USER NAME |

What this shows:

- A directory name may be short: PACK, P-O for PACK-ONE; a name that is not the start of PACK-ONE (PACK-T,
  PACK-ONE-X) is DIRECTORY NOT ENTERED.
- A user name may be short, in both names: UT, SY, RO, T. The comparison is SINTRAN's name comparison (COMPS): D-U
  fitted DOMAIN-USER (the source was found and refused later), U-T did not fit UTILITY (NO SUCH USER NAME IN MAIN
  DIRECTORY). S (SYSTEM, SCRATCH) and R (RONNY, RT) are AMBIGUOUS USER NAME (045B), in the source and in a new
  destination.
- A file name may be short (LINKAGE-L). A source with no type is a :SYMB file: LINK and CONVERT were NO SUCH FILE NAME
  though LINKAGE-LOAD-H02:UTIL and CONVERT-DOM-A03:DOM are there, (RO)TEST found TEST:SYMB. (Inference from these three
  rows; it matches the r3 measurement in `sintran-commands-2026-12-02.md`.)
- `(:SY)` is the default directory with a short user.
- Another user's existing file as the destination: NOT WRITE ACCESS (106B); a new file of another user: NOT DIRECTORY
  ACCESS (070B).
- `(FL-US)X`, a missing file of FLOPPY-USER (0 pages reserved), printed NO SPACE IN DEFAULT DIRECTORIES (073B), where
  `(T)X` (TEST, 200 pages) printed NO SUCH FILE NAME. Section 5 measures this further.

## 2. DELETE-FILE and LIST-FILES (run 2)

Q1:DATA, Q2:DATA and Q3:DATA were made with COPY-FILE first.

| Typed | Printed |
|---|---|
| `DELETE-FILE (PACK-ONE:SY)Q1:DATA` | nothing (deleted) |
| `DELETE-FILE (P:SYSTEM)Q2:DATA` | nothing (deleted) |
| `DELETE-FILE (:SY)Q3:DATA` | nothing (deleted) |
| `DELETE-FILE (R)X:DATA` | AMBIGUOUS USER NAME |
| `DELETE-FILE (PACK-T:SYSTEM)X:DATA` | DIRECTORY NOT ENTERED |
| `DELETE-FILE (SYSTEM-X)X:DATA` | NO SUCH USER NAME IN MAIN DIRECTORY |
| `DELETE-FILE (PACK-ONE:NOSUCH)X:DATA` | NO SUCH USER NAME |
| `DELETE-FILE (RO)TEST:SYMB` | NOT DIRECTORY ACCESS |
| `LIST-FILES (UT)LIN,TERMINAL` | `FILE 2 : (PACK-ONE:UTILITY)LINKAGE-LOAD-H02:UTIL;1` |
| `LIST-FILES (P:D-U)CONV,TERMINAL` | `FILE 0 : (PACK-ONE:DOMAIN-USER)CONVERT-DOM-A03:DOM;1` |
| `LIST-FILES (S)HELLO,TERMINAL` | AMBIGUOUS USER NAME |
| `LIST-FILES (PACK-T:SYSTEM)HELLO,TERMINAL` | DIRECTORY NOT ENTERED |
| `LIST-FILES Q,TERMINAL` | nothing (the Q files were deleted) |

DELETE-FILE prints the error without the name, as it did before (M70). The same rules hold as in COPY-FILE: one name
lookup. With a directory named, a user that is not there is NO SUCH USER NAME (046B); without one, NO SUCH USER NAME
IN MAIN DIRECTORY (047B), as in round 19 (`round19-lane2-2026-12-13.md` section 3).

Run 1's LIST-FILES lines (typed without an output file) are not used: each asked OUTPUT FILE: and took the next line
as the answer.

## 3. Not measured

- A directory entered from a floppy or a second disc. Lane B's case `(210518:FL-US)UE-INSTALL:PROG` puts a short
  directory and a short user of such a directory together; the parts were measured here on PACK-ONE only.
- A short name that fits two entered directories (027B) at a command.
- Monitor calls (50B OPEN and the others) with a short user or a `-` in a user name. 44B and 213B were measured with
  plain starts of names before (`sessions-2026-12-02.md`, `moncall-256b-nd100-2026-12-09.md`).

## 4. Built

ndmonlib: `mon_name_owner` (src/support/mon_path.c) is the one lookup of `(DIR:USER)`: the directory through the
entered list (whole or short, `mon_directory_find`), the user with COMPS against the users of that directory (the
root's user list for the main directory, the folders of an entered directory that has its own). COPY-FILE (source and
destination), DELETE-FILE and LIST-FILES use it; the COPY-FILE-only check `copy_name_without_directory` is gone.
`mon_user_match` (44B, 213B, 241B, 50B's 047B check) compares with COMPS too. The 073B rows: section 5.

## 5. A user with no pages reserved (run 3, ndmonlib BUGS M170)

FLOPPY-USER and RT have 0 pages reserved; BPUN-FILES has 1000 and no files; UTILITY and TEST have pages.

| Typed | Printed |
|---|---|
| `COPY-FILE "Q1:DATA" (FLOPPY-USER)X` | `"(FLOPPY-USER)X"` NO SPACE IN DEFAULT DIRECTORIES |
| `COPY-FILE "Q2:DATA" (FLOPPY-USER)X:DATA` | `"(FLOPPY-USER)X:DATA"` NO SPACE IN DEFAULT DIRECTORIES |
| `COPY-FILE "Q3:DATA" (RT)X` | `"(RT)X"` NO SPACE IN DEFAULT DIRECTORIES |
| `COPY-FILE "Q4:DATA" (BPUN-FILES)X` | `"(BPUN-FILES)X"` NO SUCH FILE NAME |
| `COPY-FILE "Q5:DATA" (UTILITY)X` | `"(UTILITY)X"` NO SUCH FILE NAME |
| `COPY-FILE "Q6:DATA" (TEST)X` | `"(TEST)X"` NO SUCH FILE NAME |
| `DELETE-FILE (FLOPPY-USER)X:DATA` | NO SPACE IN DEFAULT DIRECTORIES |
| `DELETE-FILE (RT)X:DATA` | NO SPACE IN DEFAULT DIRECTORIES |
| `LIST-FILES (FLOPPY-USER)X,TERMINAL` | NO SPACE IN DEFAULT DIRECTORIES |
| `LIST-FILES (RT),TERMINAL` | NO SPACE IN DEFAULT DIRECTORIES |
| `COPY-FILE (FLOPPY-USER)X HELLO:C` | `"(FLOPPY-USER)X"` NO SPACE IN DEFAULT DIRECTORIES |
| `COPY-FILE (RT)X HELLO:C` | `"(RT)X"` NO SPACE IN DEFAULT DIRECTORIES |
| `GIVE-USER-SPACE FLOPPY-USER 10` | nothing |
| `COPY-FILE "Q7:DATA" (FLOPPY-USER)X` | `"(FLOPPY-USER)X"` NO SUCH FILE NAME |
| `GIVE-USER-SPACE RT 10` | nothing |
| `COPY-FILE "Q8:DATA" (RT)X` | `"(RT)X"` NO SUCH FILE NAME |
| `COPY-FILE "Q9:DATA" (BPUN-FILES)X:DATA` | `"(BPUN-FILES)X:DATA"` NO SUCH FILE NAME |

So a file of a user with no pages reserved that is not there is NO SPACE IN DEFAULT DIRECTORIES (073B) in COPY-FILE
(both names), DELETE-FILE (where another user's file that is there gave NOT DIRECTORY ACCESS) and LIST-FILES; it is
the pages, not having no files (BPUN-FILES), and GIVE-USER-SPACE turns it back into NO SUCH FILE NAME. Why the file
system answers so (a user with no pages has no place for its file entries) is NOT VALIDATED: read off the rows only.
Not measured: a user with no pages that has a file; a monitor call (50B OPEN) on such a user.

Built: ndmonlib's shared file lookup answers 073B for a file that is not there of a user whose USERS.JSON entry has
`ndfs.pages_reserved` 0, in all three commands; DELETE-FILE looks such a user's file up before its 070B for another
user.
