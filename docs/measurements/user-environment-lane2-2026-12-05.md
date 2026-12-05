# User Environment C02 on lane 2, and what NOTIS-DS-NO-D04 does with it (2026-12-05)

Why: NOTIS-DS-NO-D04 in sintranx ends with `Error occured when trying to communicate with UE server:
16962`, because nobody holds the XMSG name `*UEXPM` (sintranx `src/docs/plan-xmsg.md` section 8).
The owner chose (2026-12-05) to install User Environment on lane 2 first and see who holds that name.

Where: lane 2 = SINTRAN III VSX/500 L with XMSG 210373M on nd100x, a private copy of the lane-2 pack
`ND5000.IMG` with a floppy controller added (`[controller.floppy.0]`), driven with
`tools/image/nd-session.sh`. Run by Claude for the owner. The master pack was not changed; the copy
was deleted after the run.

## 1. The floppies

ND archive (RetroCoreLabs norskdata-software-archive), product ND-210518, version C02, English,
1.2 MB floppies, each checked by md5:

| Floppy | md5 | What it holds |
|---|---|---|
| `210518C02-EN-01D` | c339bde88a55217fd71d5cf62e744eb5 | the installer `UE-INSTALL-C01:PROG` and its macro `UE-INSTAL-EN-C02:COM`, English texts |
| `210518C02-XX-01D` | abb222a0b256ad8927bf9b23c7992037 | UE-PMAN-MAIN, UE-PMAN-EXT, UE-RUN, UE-LOGIN, UE-MENU, UE-MEUTIL, UE-MEMAIN, UE-ST-LAMU |
| `210518C02-XX-02D` | a4ee8563f54800d37923bd9e2933e19d | UE-FUNC-C02, **UE-PSERVER-C02** (the profile server), NDP-COMPILER-E, the UE program library |

C is the version the User Environment guide recommends for SINTRAN L (NDInsight
`Operations/SINTRAN/USER-ENVIRONMENT-GUIDE.md`, version table). C03 has no English floppy in the archive.

## 2. The install, as SYSTEM

`ENTER-DIRECTORY 210518C02-EN,FLOPPY-DISC-1,0`, then `(210518C02-EN-01D:FLOPPY-USER)UE-INSTALL-C01`.
The installer is an XCOM macro. Answers given (the default unless named):

- `Terminal type`: 53 (Tandberg-TDV2200/9-ND NOTIS); the terminal had none.
- `Select A or B`: A (basic and English modules).
- `Do you want to stop and do the reconfiguration (default: Yes)`: **N**. The installer found "the adp
  segment" not switched on (the LAMU option, set with S3-CONFIG "mon adp"); the default Yes aborts the
  install. No goes on without that option.
- It created SINTRAN user USER-ENVIRONMENT and asked for 1230 more pages for it:
  `@GIVE-USER-SPACE PACK-ONE:USER-ENVIRONMENT 1300` typed at its prompt.
- The three floppies in the order it asked: EN-01D, XX-01D, XX-02D (swapped with nd100x's pipe control
  `eject 0` / `mount 0`).
- At the end it loaded and dumped the programs reentrant, ran `@UE-FUNC-C START`, printed
  `UE P.server is started`, enabled UE on every terminal and ended with
  `** The User Environment version C02 installation is complete. **`. It tells to put
  `@MODE (USER-ENVIRONMENT)UE-LOAD:MODE,,` and `@MODE (USER-ENVIRONMENT)UE-ENABLE:MODE,,` in HENT-MODE and
  `@UE-FUNC-C START` ("NOT @RT UEXPS !!") after the start of XMSG in LOAD-MODE.

`LIST-RT-DESCRIPTION UEXPS` after it: an RT program on segment 132B, priority 101B, ring 0, in the time
queue (RTWT).

## 3. Who holds `*UEXPM`

XMSG-COMMAND `LIST-NAMES,,` after the install:

```
System   Port  Free SPs   Name
   100     3             *XM-FIDO.
   100     4             *BOPCOM-CONTROL.
   100     5             *BOPCOM-DATA.
   100     9             *UEXPM.
```

Before the install the pack had ports 3, 4, 5 named and no `*UEXPM`
(`xmsg-xroute-letter-2026-12-04.md`). The name came with `UE-FUNC-C START`, which starts the RT program
UEXPS (the UE Profile Server, file `(USER-ENVIRONMENT)UE-PSERVER-C02:PROG`). So `*UEXPM` is held by
UEXPS on port 9. Not seen: the XSNAM letter itself (no XMSG trace was taken).

## 4. NOTIS-DS-NO-D04

Files from `210691D04-NO-01D` (NOTIS-DS-NO-D04:PROG) and `210691D04-XX-01D` (DS-SEG1-D04, DS-SEG2-D04),
copied from the floppy to SYSTEM, then the installer's three lines
(`reentrant-segments-2026-12-04.md` section 2): `LOAD-REENTRANT-SEGMENT` DS1D and DS2D,
`DUMP-PROGRAM-REENTRANT NOTIS-DS ... DSD`. The NOTIS-DS installer itself was not run, so its database
files (`DS-DB-*:ISAM`, NOTIS family install guide section 5.3) do not exist.

| How logged in | `NOTIS-DS` printed |
|---|---|
| SYSTEM at the plain SINTRAN log-in, UEXPS running | `You must be logged in thru User Environment to use NOTIS-DS.` then `@` |
| SYSTEM through the UE log-in form (name SYSTEM, a new password, empty project password), main menu choice 7 "Go to SINTRAN" | `000056B: No such file name` then `@` |

The UE log-in on terminal 1 after `LOGOUT` and ESCAPE: `Security check ...`, `This terminal type is
unknown` / `Terminal type?` (53 given), then a TDV 2200 form "U S E R   E N V I R O N M E N T"
(ND-210518-C02) with `Enter your name`, `Enter password`, `Project password`, then the MAIN MENU:
1 Word Processing, 2 Other NOTIS Products, 3 Change User Area, 4 File Manager, 5 Profile Manager,
6 Special functions, 7 Go to SINTRAN.

So with UEXPS up NOTIS-DS passes its UE check and stops at a file it cannot find. Which file is not
measured (no trace); the missing database is the reading that fits, not a proof. Next: run the NOTIS-DS
installer `INSTALL-DS-D` on such a pack, then NOTIS-DS again.
