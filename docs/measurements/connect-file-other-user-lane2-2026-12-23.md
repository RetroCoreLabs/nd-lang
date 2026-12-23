# CONNECT-FILE by SYSTEM on another user's file, lane 2 (2026-12-23)

MON lane low, measured by lane B (run `qcf71`, logs in WSL `~/laneB-keep/qcf71`). SINTRAN III VSX/500 L on nd100x, a
private copy of the pack. Run by an AI session; no real ND hardware.

Why: under sintranx, CONNECT-FILE of another user's file stopped by name for every mode but RX and W ("CONNECT-FILE of
another user's file with this mode or access (not measured)").

## Set-up, as RONNY on the same pack copy

- CREATE-FILE X:DATA, Y:DATA and Z:DATA,0.
- SET-FILE-ACCESS: X R,R,RWACD; Y W,W,RWACD; Z N,N,RWACD. FILE-STATISTICS showed the access lines for Y and Z as set;
  for X it printed nothing and went back to @ (not followed).
- As SYSTEM, `CREATE-FILE (RONNY)X:DATA,0` gave NOT DIRECTORY ACCESS: SYSTEM may not create a file in RONNY's
  directory.
- USER-STATISTICS RONNY: default public access NONE, default friend access READ, WRITE, APPEND, COMMON, DIRECTORY.
  The friend list itself was not read. Each file has the same public and friend tier, so these runs cannot show
  whether SYSTEM counts as a friend or as the public.

## As SYSTEM: CONNECT-FILE (RONNY)name:DATA number mode

Each followed by LIST-OPEN-FILES TERMINAL and CLOSE-FILE; file numbers 145B-174B.

| Mode | X (R,R) | Y (W,W) | Z (N,N) |
|---|---|---|---|
| R | opens | NOT READ ACCESS | NOT READ ACCESS |
| RX | opens | NOT READ ACCESS | NOT READ ACCESS |
| RC | NOT READ AND COMMON ACCESS | NOT READ AND COMMON ACCESS | NOT READ AND COMMON ACCESS |
| W | NOT WRITE ACCESS | opens | NOT WRITE ACCESS |
| WX | NOT READ AND WRITE ACCESS | NOT READ AND WRITE ACCESS | NOT READ AND WRITE ACCESS |
| RW | NOT READ AND WRITE ACCESS | NOT READ AND WRITE ACCESS | NOT READ AND WRITE ACCESS |
| WA | NOT WRITE AND APPEND ACCESS | NOT WRITE AND APPEND ACCESS | NOT WRITE AND APPEND ACCESS |
| WC | NOT READ, WRITE AND COMMON ACCESS | NOT READ, WRITE AND COMMON ACCESS | NOT READ, WRITE AND COMMON ACCESS |

- An open file is listed as `FILE NUMBER 000145 : (PACK-ONE:RONNY)X:DATA;1`.
- After every refusal LIST-OPEN-FILES showed only file 100B (SCRATCH01), and CLOSE-FILE of the number printed nothing.

## The rule read from the table

Each mode needs a set of rights: R and RX read; RC read and common; W write; WX and RW read and write; WA write and
append; WC read, write and common. When any right in the set is missing, the refusal names the whole set, not only
the missing right: WX on Y, which has write, still gave NOT READ AND WRITE ACCESS.

## Built

ndmonlib `run_connect_file` (`src/support/mon_command_line.c`, `connect_needs`): another user's file is looked up,
the logged-in user's tier of its access word is taken, and the mode's set decides: refused with the text of the set,
or opened as an own file is. Tests: ndmonlib `test/unit/test_command_line.c`, the qcf71 cases with LANE2 as the owner.
