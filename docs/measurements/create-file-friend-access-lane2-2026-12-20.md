# CREATE-FILE in another user's directory: which right it needs, lane 2 (2026-12-20)

## The rule

Measured on real SINTRAN III (lane 2). Cases 0 to 5 are below, and the earlier cases are on
[create-file-user-prefix-70b-lane2-2026-12-20.md](create-file-user-prefix-70b-lane2-2026-12-20.md).

- To create a file in another user's directory (`CREATE-FILE (SYSTEM)NAME:TYPE,...`), the caller needs the
  DIRECTORY right (D) at the access level that applies to it in that directory. That is the friend level
  if the caller is a friend of the owner, otherwise the public level.
- COMMON (C) does not matter. D without C works; C without D is refused.
- When the caller has no D, SINTRAN prints `NOT DIRECTORY ACCESS` on the terminal and makes no file.
- A file that is already there gives `FILE ALREADY EXISTS` and is left as it was.
- MON 70B (a command from a program) never skips. Success and errors both return to the next instruction,
  and SINTRAN prints any error text itself.
- The new file belongs to the directory's owner, not to the caller, and it gets the owner's default file
  access.
- A command given through 70B and the same command typed at `@` behave the same.
- The page count decides the kind of file: `,0` makes an indexed file of 0 pages, and `,5` makes a contiguous
  file of 5 pages. Both have 0 bytes.

## The measurement

Lane B, for the core / ndmonlib lane. This follows create-file-user-prefix-70b-lane2-2026-12-20.md. There,
LANE2 got `NOT DIRECTORY ACCESS` for `CREATE-FILE (SYSTEM)...`. The question here: does that depend on
LANE2's rights in SYSTEM's directory?

Setup:
- real SINTRAN III VSX/500 L on nd100x, a private copy of the base pack ND5000.IMG;
- the work user LANE2 is added by `ndtool --useradd`;
- the probe `tools/image/nd100-probes/CFC.MAC` is put on SYSTEM. It makes one 70B call with
  `CREATE-FILE (SYSTEM)CFX1:DATA,0`, then prints ` N` (P+1) or ` S` (skip) and A D T X, as CFA does;
- the run: `tools/image/lane2-commands.sh` with `lane2-commands/CFU2.cmds`. LOGOUT, then ESCAPE and a
  log-in switch between SYSTEM and LANE2. SYSTEM checks the file and deletes it between tries.

## Case 0: the state of the pack (the same base pack as the earlier run)

```
LIST-FRIENDS ,,              (as SYSTEM)
FRIEND 0 : RT
              ACCESS : READ, WRITE, APPEND, COMMON

USER 0 : PACK-ONE:SYSTEM
              DEFAULT PUBLIC ACCESS : READ
              DEFAULT FRIEND ACCESS : READ, WRITE, APPEND
              DEFAULT OWN ACCESS : READ, WRITE, APPEND, DIRECTORY

USER 9 : PACK-ONE:LANE2
              DEFAULT PUBLIC ACCESS : READ
              DEFAULT FRIEND ACCESS : READ, WRITE, APPEND
              DEFAULT OWN ACCESS : READ, WRITE, APPEND, COMMON, DIRECTORY
```

So in the earlier run, LANE2 was not a friend of SYSTEM. It got SYSTEM's public tier, READ only.

## Results

| Case | LANE2's rights in SYSTEM | 70B from PCFC | Typed at @ | File made |
|---|---|---|---|---|
| 1 | friend, `SET-FRIEND-ACCESS LANE2,RWA` | `NOT DIRECTORY ACCESS`, N, A D T X 000017 000001 000002 000003 | `NOT DIRECTORY ACCESS` | no (SYSTEM's DELETE-FILE: `NO SUCH FILE NAME`) |
| 2 | friend, `SET-FRIEND-ACCESS LANE2,RWACD` | no text, N, 000017 000001 000002 000003 | no text | yes |
| 3 | not a friend (DELETE-FRIEND), SYSTEM's default public `RWACD` | no text, N, 000017 000001 000002 000003 | no text | yes |
| 4 | friend, `SET-FRIEND-ACCESS LANE2,RWAD` (directory, no common) | no text, N, 000017 000001 000002 000003 | no text | yes |
| 5 | friend, `SET-FRIEND-ACCESS LANE2,RWAC` (common, no directory) | `NOT DIRECTORY ACCESS`, N, 000017 000001 000002 000003 | `NOT DIRECTORY ACCESS` | no (SYSTEM's DELETE-FILE: `NO SUCH FILE NAME`) |

The text from 70B comes as before: CR LF `000001:` CR LF `NOT DIRECTORY ACCESS` CR LF, then ` N ...`.

So the right that counts is DIRECTORY, from the tier that applies to LANE2 in SYSTEM's directory:
the friend tier when LANE2 is a friend, otherwise public. COMMON does not matter: D without C makes the
file (case 4), and C without D gives `NOT DIRECTORY ACCESS` (case 5). Cases 4 and 5 were separate runs,
`lane2-commands/CFU3.cmds` and `CFU4.cmds`, each on a fresh private copy of the pack. In case 4 the file
looked the same as in case 2 (SYSTEM's default access).

## The file afterwards

The file is SYSTEM's, and it gets SYSTEM's default access, even though LANE2 made it.

Case 2, made by LANE2 through 70B and also at @ (the same both times):

```
FILE 96 : (PACK-ONE:SYSTEM)CFX1:DATA;1
           PUBLIC ACCESS : READ
           FRIEND ACCESS : READ, WRITE, APPEND
           OWN ACCESS : READ, WRITE, APPEND, DIRECTORY
           OPENED 0 TIMES
           0 PAGES , 0 BYTES IN FILE
```

Case 3, with SYSTEM's default public tier set to RWACD (through 70B and at @, the same):

```
FILE 96 : (PACK-ONE:SYSTEM)CFX1:DATA;1
           PUBLIC ACCESS : READ, WRITE, APPEND, COMMON, DIRECTORY
           FRIEND ACCESS : READ, WRITE, APPEND
           OWN ACCESS : READ, WRITE, APPEND, COMMON, DIRECTORY
           OPENED 0 TIMES
           0 PAGES , 0 BYTES IN FILE
```

LANE2's own defaults have COMMON in OWN, and the file's OWN tier does not. So it is NOT LANE2's
defaults. The OWN tier in case 3 follows SYSTEM's new default (RWACD).

`SET-DEFAULT-FILE-ACCESS` asks three questions, in this order:
`PUBLIC ACCESS (R,W,A,C,D IN COMBINATIONS OR N): `, then FRIEND, then OWN.

## Restored afterwards

The file was deleted, `DELETE-FRIEND LANE2` was run, and the default access was set back to R / RWA / RWAD.
USER-STATISTICS and LIST-FRIENDS then showed the same values as case 0. The pack is a private copy, and it
was thrown away after the run.
