# sintranx B2 sweep, 2026-12-19

The user-style sweep of sintranx (sintranx PLAN B2): `src/tests/test_console_sweep.py`, all five parts, 6 jobs, on
a private copy of the B1 test root. sintranx master 8c8a038 (pins as committed there). No real ND hardware.

The copy of the B1 root was first run through `src/tools/fill-run-root.sh` (sintranx 8c8a038), which now gives
each user the object blocks its files need (sintranx BUGS S114, the owner's decision 2026-12-19): SYSTEM, with 834
files, got 4 blocks. Without that, CREATE-FILE answered ATTEMPT TO CREATE TOO MANY FILES and 6 everyday checks
failed (a first run the same day). The B1 root itself was not changed. The copy had no XMSG link.

## 1. Results

| Part | 2026-12-12 | 2026-12-19 |
|---|---|---|
| everyday | 17 of 17 | 17 of 17 |
| desktop | 17 of 17 | 17 of 17 |
| MODE jobs | 14 of 14 with a fault line | 14 of 14 with a fault line (the same 14 files) |
| commands | 506 checks: 322 not in sintranx yet, 83 AMBIGUOUS COMMAND, 77 ask, 23 answer | 506 checks: 282 not in sintranx yet, 31 not done (stopped by name), 83 AMBIGUOUS COMMAND, 84 ask for input, 26 answer |
| programs | 798: 298 stopped, 235 wait for input, 127 no output after 20 s, 132 ended, 6 commands | 798: 152 stopped, 284 wait for input, 127 no output after 20 s, 180 ended, 52 commands (3 with AMBIGUOUS COMMAND) |

Of the 152 programs counted as stopped, 116 printed SINTRAN III's own `ERROR 24 ... PRIVILEGED INSTRUCTION`
(measured on lane 2; not a gap) and 36 stopped by name (section 2).

The 52 "commands" are :BPUN names whose load answered with a loader text instead of starting: mostly
`CHECKSUM ERROR` and `END OF FILE` (COS-* :BPUN files), `DIMS-1453F:BPUN` with "address 0B is not mapped", and the
name `A` (AMBIGUOUS COMMAND). Whether lane 2 gives the same texts for these files was not checked in this round.

## 2. Programs stopped by name

| Stop (last lines of the screen) | Programs |
|---|---|
| 321B UEAdministrator function 7 after a program that ended neither by 0B, 65B nor a user break: not measured | INST-WP-100-M04, INST-WP-100-M02, INST-WP-100-M03, INSTALL-DS-D, UE-LOGIN-C03, UE-MENU-B00 |
| 215B GetObjectEntry of `(SYSTEM)FIL-EXTR-2"32B:PROG`: file information needs a user name and NAME:TYPE in full | UE-RENAME-A01, UE-RENAME-A00, UEER-RENAME-D00, UE-INSTALL-C, XTRA-IN-S5-C06 |
| a directory part (DIR:USER) (not measured); the call itself had scrolled off the kept screen | DOC-IN-S5-C05, UNIQ-IN-S1-C06, UNIQ-IN-S5-C06, XTRA-IN-S1-C06 |
| invalid instruction 0x00 at program address 0, not handled by the program | NFS-SERVICE-A00:DOM, NFS-FS-A00:DOM, NFS-PM-A00:DOM, NFS-PC-A00:DOM |
| 120B WriteToFile with a wait flag other than 0 was not measured | DS-BSSEG-D04:BPUN, DS-BSSEG-D03:BPUN, DS-DSSEG-D04:BPUN |
| 245B GetNameEntry name index 23B was not measured | INST-BASY-I05, INST-BASY-H00, INST-BASY-I04 |
| 315B LAMUFunction function 12B with 0B 6B 272B is not built (and one more "is not built") | TELNET-SERV-B05, XBU0001R |
| 70B LIST-TERMINATION-HANDLING BACKGROUND (SYSTEM)TEMP-FILE-36D:TEMP is not built here | COS-LIB-IN-B02 |
| 200B XROUT XSGNI whose parameter 1 is not a 16-bit 0 or a 32-bit number: not measured | COS-COSPO-C01:BPUN |
| 217B GetAllFileIndexes: user SCRATCH or its object indexes are not in a good USERS.JSON | COS-FA-SERV-E04 |
| the chosen page needs an ND disc image, and this SINTRAN root is a PC folder | IN-COS-BAS-F03 |
| 70B `(PATCH-SINTRAN:SYSTEM)FILE-TEST-48` may name a program the frontend cannot start (a shortened name?) | FILE-TEST |
| 54B DeleteFile `()X-COM-36:SAVE`: an empty user name (not measured) | INSTALL-WP-100-L |
| 336B TerminalFunction function 100B of function 106B on device 44B, array length 20 | OWS-MAIN-A01 |
| 122B ReserveResource: this device, part or wait flag was not measured | SERVER-ADM |
| 70B RELEASE-DIRECTORY without one directory name (not measured) | UE-INST-C07 |
| MON 305B from an ND-100 program is not built | SIB2-PROG-F02:BPUN |

The ones not in sintranx `src/docs/not-implemented-stops.md` before are its rows 24 to 33 (sintranx, same day).
`FIL-EXTR-2"32B:PROG` is a file of the B1 root whose name holds a `"`; it came in with the archive fill.
