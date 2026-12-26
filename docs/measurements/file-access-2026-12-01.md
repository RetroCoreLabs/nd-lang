# SINTRAN file access: 50B against the access word, 237B SetFileAccess, new files (2026-12-01)

Run by the nd-lang session, 2026-12-01. Lane 2 = SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, a
private copy of `ND5000.IMG`, user LANE2, driven by `tools/image/lane2-probes.sh`
(`LANE2_LINK_ALL=1`, data files with `LANE2_FILES`). After each run the access of every file was
read off the pack with `ndtool --stat`. Lane 1 = the same PLANC-500 G and ND Linker B01 in
`nd500x --monitor` (nd500x ac3101c, ndmonlib f65f455), a private root under `/tmp`, user GUEST. No
real ND hardware. One run of each probe on each lane.

The access word (NDInsight `SINTRAN/Filesystem/on-disk-format/object-entry.md` 4.2): own tier bits
0-4, friend 5-9, public 10-14, in each R=1 W=2 A=4 C=8 D=16. The default of user LANE2 (made with
`ndtool --useradd`) is public R, friend RWA, own RWACD (04377B).

## 1. Probe G50R (`tools/image/nd500-probes/G50R.PLNC`)

Files G50RA:DATA and G50RB:DATA (10 bytes) put on LANE2 first. Printed: case, N (normal) or R
(error return), ERRCODE octal, file number octal.

```
 1 N      0  37777777777     237B G50RA public N, friend N, own R
 2 R    106            0     50B access 0 (sequential write)
 3 N      0          101     50B access 1 (sequential read)
 4 R    110            0     50B access 5 (append)
 5 R    113            0     50B access 2 (random read or write)
 6 N      0          101     50B access 3 (random read)
 7 N      0  37777777777     237B N, N, RWA  (own had no D)
 8 N      0  37777777777     237B R, RWA, RWACD  (own had no D)
 9 R     56  37777777777     237B NOSUCHR:DATA
10 R     21  37777777777     237B G50RB R, R, X
11 N      0  37777777777     237B G50RB N, N, D
12 R    111            0     50B G50RB access 1 (own D)
13 N      0  37777777777     237B G50RB N, N, WAD
14 R    111            0     50B access 1 (own WAD)
15 N      0          101     50B access 5 (own WAD)
16 N      0          101     50B access 0 (own WAD)
17 N      0  37777777777     221B G50RN:DATA
18 N      0          101     50B "G50RQ" access 0 (quoted new name)
19 R     76            0     50B "G50RA" access 1 (quoted name, file there)
20 N      0  37777777777     237B G50RB R, RWA, RWACD
21 N      0  37777777777     237B G50RN RW, RWA, RWACD
```

Access afterwards: G50RA and G50RB public R, friend RWA, own RWACD; G50RN public RW, friend RWA,
own RWACD; G50RQ (made by case 18) public R, friend RWA, own RWACD, so a quoted new name gets the
user's default. G50RB had 0 bytes (case 16 opened it with access 0 and closed it).

## 2. Probe G50S (`G50S.PLNC`), the cases G50R left open

```
 1 N      0  37777777777     237B own WD
 2 R    110            0     access 5
 3 R    113            0     access 2
 4 R    113            0     access 4
 5 N      0  37777777777     237B own AD
 6 R    106            0     access 0
 7 R    110            0     access 5
 8 R    113            0     access 2
 9 N      0  37777777777     237B own RD
10 R    113            0     access 4
11 N      0  37777777777     237B own RWD
12 N      0          101     access 2
13 N      0          101     access 4
14 N      0  37777777777     237B public R, own D
15 R    111            0     access 1  (the owner does not get the public tier)
16 N      0  37777777777     237B friend R, own D
17 R    111            0     access 1  (nor the friend tier)
18 N      0  37777777777     237B own rwacd (lower case)
19 N      0          101     access 1
20 R     70  37777777777     237B (SYSTEM)MON-CALL-NAMES-A:DATA
21 R    106            0     50B (SYSTEM)MON-CALL-NAMES-A access 0
22 N      0          101     the same, access 1
23 N      0  37777777777     237B own '' (empty text)
24 N      0  37777777777     237B own NR
```

G50SA afterwards: public N, friend N, own R (so "NR" is R). (SYSTEM)MON-CALL-NAMES-A:DATA: public
R, friend RWA, own RWAD: LANE2 got the public tier.

## 3. Probes G50T and G50U: an empty access text

G50T gave three normal returns, but every file stayed at the default word, so "unchanged" and "the
default" could not be told apart. G50U first sets each file to public N, friend R, own RW, then:

| Call | Access afterwards |
|---|---|
| G50TA: R, RWA, '' | public R, friend RWA, own **RW** |
| G50TB: '', RWA, RWACD | public **N**, friend RWA, own RWACD |
| G50TC: R, '', RWACD | public R, friend **R**, own RWACD |

An empty text leaves that tier as it was.

## 4. The rules this gives (built in ndmonlib f65f455, `src/support/mon_file_rights.c`)

| 50B access code | needs | refusal |
|---|---|---|
| 0 sequential write | W | 106B |
| 1 sequential read, 3 random read | R | 111B |
| 2 random read or write, 4 sequential read or write | R and W | 113B |
| 5 append | W and A | 110B |

- The owner gets the own tier only; another user gets the public tier (a friend gets the friend tier
  ANDed with the friend's letters: from the manual, not measured).
- 237B: the owner may set any access with or without D; lower case counts; N adds nothing; X gives
  021B; a missing file 056B; LANE2 on a SYSTEM file with public R 070B; an empty text keeps the tier.
- A new file (221B, quoted 50B name) gets its user's default access.

**Inference, not measured:** that W alone is enough for access 0 (W was always measured with A);
that 3 gives 111B like 1; that the access is checked before the "already open" checks; codes 6 to
11 (ndmonlib stops by name unless the tier holds R, W, A and C); a name without a type in 237B is
NAME:SYMB (the manual, page 447); SYSTEM, or a user with D, on another user's file (ndmonlib does not stop
by name here: mon_rights_for_user gives SYSTEM, like any user that is neither owner nor friend, the public tier;
not measured, ndmonlib BUGS.md M227, lane 2 boot 163 measures it).

Where ndmonlib keeps it (owner's decision 2026-12-01): the word in `NAME.TYPE.xat` under `rights`
(RetroIO's key), the creator under `rights.owner`; a file with no word uses `ndfs.access_bits`, else
the folder user's `ndfs.default_file_access` in USERS.JSON, else 04377B. Friends from USERS.JSON
`ndfs.friends` ("GUEST=RWA,OPER=R"). A `SCRATCH-NNNNN` name is the running user's own file: only
ndmonlib's host layout puts it in the SCRATCH folder (the NC compile opens SCRATCH-00001:CAT with
access 2; the first build refused it with 113B, fixed in ndmonlib d49ed2b).

## 5. Results in the nd500x shell (lane 1)

- G50R and G50S compiled with PLANC-500 G, linked and run in the shell print the same lines as on
  lane 2 (all 21 and all 24 cases, compared with `diff`). The words left in the side files equal the
  lane-2 access (G50RN 3327 = public RW, friend RWA, own RWACD). G50U leaves 1251, 255 and 1087,
  the lane-2 access of section 3.
- ND C: the 237B source of `moncall-237b-214b-2026-12-01.md` section 1 (FW:C), NC-A06, LINKER-B01
  with the pack's C job as the user's LINKER-AUTO-FORT:JOB, run: `OPEN 1`, `END`, `program FW
  terminated`, as on lane 2. FW1:SYMB is 5 bytes `ABC` CR LF, word 1087 (public R, friend R, own
  RWACD), the lane-2 access.
- A wider stdio program with the hand-made `500-stdio.h` (fopen w, fprintf, fputs, fileno, fclose,
  fopen r, getc loop, feof, ferror, fopen a) runs to the end: `W 1`, `FILENO 1`, `R 1`,
  `N 12 EOF 0 ERR 0`, `A 1`, `N2 18`; the file holds `LINE 42` CR LF `TWO` CR LF `THREE` CR LF
  (21 bytes). The getc loop counted 12 of 14 bytes, putchar printed nothing and feof gave 0 after
  EOF. **Not compared with lane 2**: whether this is NC-LIB, the hand-made header's `_iobuf` layout
  (BUGS.md P11) or the emulator is not known.
- tools/moncall/run-nd500.sh (18 ND-500 monitor-call probes): all output equal; M221 and M50 first
  failed only because the new `.xat` files were listed as made files. `compare-files.sh` now skips
  side files (`.xat`, `.xat.bad`, `.xat.tmp`), the rule every ndmonlib directory walk uses.
- FILE-COMPARE (the table of `moncall-50b-terminal-2026-12-01.md`): the same answers.
- ndmonlib ctest 13 (12 passed, terminal_types skipped as before); nd500x ctest 65 of 65.

Not run in this round: FORTRAN-500, LED, WP-500, the ADA demo (no ADA install is kept; the one of
`ada-install-2026-12-01.md` was deleted with its /tmp folder).
