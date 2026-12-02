# User Environment C02 on lane 2, and how WP-500 checks for it, 2026-12-02

Who and where: the nd-lang session. Lane 2 = SINTRAN III VSX/500 L on nd100x (nd100x da89bd5 build) with its
emulated ND-5000; lane 1 = nd500x `--monitor` (nd500x 0cffec9, ndmonlib 060a532). No real ND hardware.
Follows `fortran500-2026-12-02.md` section 4.

## 1. Install of User Environment C02 (English) with ND's installer

Pack: a private copy of `~/lane2-packs/fortran500/FORTRAN500-INSTALLER.IMG` (the kept one was never
booted). Floppies from the software archive, by md5: `210518C02-EN-01D` (c339bde8...),
`210518C02-XX-01D` (abb222a0...), `210518C02-XX-02D` (a4ee8563...). Script: nd100x
`tools/installs/user-environment-c02/install.py`; every answer in it is from a real screen.

- The installer is `(210518C02-EN-01D:FLOPPY-USER)UE-INSTALL-C01`, a command processor (its own text:
  "XCOM Extended command processor") that runs the command file `UE-INSTAL-EN-C02:COM` (MARCH 1987,
  "2. part: Language dependant"). It is started as SYSTEM after `@ENTER-DIRECTORY` of the EN floppy,
  as the product sheet ND-895256 (version D07) says for D07.
- Questions, in order, and the answers given: `Terminal type:` 53 (its own list: "53 -
  Tandberg-TDV2200/9-ND NOTIS"; the console has no terminal type on these packs); `Type "return" to
  continue`; `Select A or B` A (basic modules and English); go on Y; Menu Editor Y; UE program library
  Y; Profile Server segment fixed N; log-in attempts 7 (Return); minutes before a lock is reset 20
  (Return); password change option N; ADP segment: "You have got the adp segment on your machine, but
  it is not switched on", stop and reconfigure N; integration functions Y; clock update Y; other
  directory for USER-ENVIRONMENT Return; "1230 more pages must be given to SINTRAN user
  PACK-ONE:USER-ENVIRONMENT" answered with its own hint `@GIVE-USER-SPACE PACK-ONE:USER-ENVIRONMENT
  1230`, then Return.
- It made user USER-ENVIRONMENT itself (`@CREATE-USER USER-ENVIRONMENT`), copied the files of the three
  floppies (it names them by directory name: `210518C02-EN`, `210518C02-XX-01`, `210518C02-XX-02`, and
  asks for each with `Insert floppy ... in floppy station 1 unit 0 and type "CR".`), dumped the :CONF
  files into the programs, wrote UE-LOAD:MODE and UE-ENABLE:MODE (enable on all terminals Y; "This is
  terminal number: 1D."), loaded and dumped UE reentrant, started the profile server (`1988-12-16
  09:36:02 UE P.server is started`), enabled the terminals, and ended `** The User Environment version
  C02 installation is complete. **`. `UE-ERMSG-EN-c00:ERR` was not copied: "a more recent revision
  present" (the pack has UE-ERMSG-EN-C12).
- Its closing text: "Insert in the HENT-MODE file: @MODE (USER-ENVIRONMENT)UE-LOAD:MODE,, / @MODE
  (USER-ENVIRONMENT)UE-ENABLE:MODE,, ... Insert in the LOAD-MODE file (behind the point where you start
  XMSG): @UE-FUNC-C START (NOT @RT UEXPS !!)". The pack has no HENT-MODE; its boot job is
  `(SYSTEM)LOAD-MODE:BATC`. The script adds `@UE-FUNC-C START` there after `@START-XMSG`/`@HOLD 3 2`
  (with ndtool, emulator stopped). Without the HENT-MODE lines, a second boot still showed UE's log-in
  on the console: the reentrant programs and the enabled terminal stay on the pack.
- After a second boot: `UE P.server is started` from LOAD-MODE:BATC; ESC on the console gives
  "Security check ...", "This terminal type is unknown", "Terminal type?", and after 53 the USER
  ENVIRONMENT box `ND-210518-C02` with `Enter your name`, `Enter password`, `Project password`.

Kept: `~/lane2-packs/user-env/USER-ENV-C02.IMG` with a README (no UE log-in was made on it, so SYSTEM's
UE password is still to be defined by the first log-in, as the installer says).

## 2. Log-in through User Environment and WP-500 on lane 2

On a copy of the installed pack: ESC, terminal type 53, name SYSTEM, a new password (the first log-in
defines it), empty project password -> `Preparing ...` and `M A I N   M E N U  User: SYSTEM  User area:
SYSTEM`, with 1 Word Processing, 2 Other NOTIS Products, 3 Change User Area, 4 File Manager, 5 Profile
Manager, 6 Special functions, 7 Go to SINTRAN. 7 gives `-->   S I N T R A N   I I I   User area:
SYSTEM   <---` and `@`.

WP-500 was NOT run. The WP-500-N08 files and HD00's `(DOMAIN-USER)DESCRIPTION-FILE:DESC` (md5
297dfdcb...) were put on DOMAIN-USER of that copy with ndtool. From UE's SINTRAN as SYSTEM,
`WP-500-N08` and `(DOMAIN-USER)WP-500-N08` give `NO SUCH FILE NAME`, and in the ND-500 monitor
`NO SUCH COMMAND OR DOMAIN` (old-format domains are found in the current user's DESCRIPTION-FILE).
Change User Area offers only SYSTEM (`DOMAIN-USER` -> "Unknown user area !"), and a UE log-in as
DOMAIN-USER is refused ("User name/password not recognized"). Next step: in the Profile Manager, a
personal user (or SYSTEM) with DOMAIN-USER as main or alternative user area; not done in this round.
No session, typed text or saved file to show.

## 3. How WP-500 decides it was not started through User Environment

Read on lane 1 in an nd500x instruction trace of WP-500-N08 (private root with HD00's DOMAIN-USER
files, user DOMAIN-USER), and in its code:

1. MON 312B (MOINF) with 321B: is MON 321B there.
2. MON 321B (UEADM) at 0x0809D6DC: `call 37000000321B, 3, function, area, length` with function 1 and
   length 48 bytes (0x30 = 30B words), the size of the user's UE record UEDAT that function 1 copies
   out (ND-100 probe MONQH, `nd100-compilers-shell-2026-11-30.md`).
3. 0x0809D43A-0x0809D4AF copies ten halfwords of that area (halfwords 13B, 14B, 15B, 17B, 20B, 21B,
   11B, 12B, 16B, in that order) into a record of its own.
4. 0x0809D352-0x0809D35D: `h wconv` of the record's halfword 8 (from the area's halfword 16B), `getbi`
   bit 1, and `if=go` when it is 0.
5. On that path: MON 257B / 50B open `UE-ERMSG-EN-C:ERR`, 117B reads, and 2B writes
   `You must log in via USER-ENVIRONMENT`, then MON 0B.

So the mechanism is **a MON call answer**: bit 1 of word 16B of the UEDAT record that MON 321B function
1 returns. Not a file of its own, not a segment, and no XMSG call before the message. Which program
sets that bit is not measured; UE-LOGIN writing UEDAT with MON 321B function 2 is the expected way
(inference: function 2 is the only known writer of UEDAT, MONQH).

In the shell, ndmonlib's ND-500 entry for 321B function 1 clears K and writes nothing into the area,
so WP-500 tests whatever its stack held (the trace shows halfword 20B = 0x0803 there). That is a
fault of its own, but the ND-500 argument contract (which argument is the area, by reference or by
value) is not measured on lane 2, so it was not changed.

## 4. Decision on lane 1 (XMSG)

The check itself needs no XMSG. But the answer WP-500 wants is UE's record of a user who logged in
through User Environment, and that log-in is UE-LOGIN working with the profile server UEXPS, which
works over XMSG (product sheet ND-895256: "XMSG must be running"; inference that the log-in itself
uses it). Giving WP-500 that bit in the nd500x shell would mean either faking a UE log-in or building
UE's log-in on lane 1, and the second needs the profile server over XMSG, which is on hold. Stopped
there; nothing was built for it.

Open, for a later round: (a) the UEDAT record after a UE log-in, read on lane 2 with a read-only
variant of MONQH (function 1 only); (b) the ND-500 contract of 321B function 1 measured on lane 2;
(c) a UE personal user with user area DOMAIN-USER, then the WP-500 session (type text, save, leave).

## 5. MON 321B function 1 from the ND-500, measured on lane 2 (later the same day)

Who and where: the nd-lang session, lane 2 (nd100x, SINTRAN III VSX/500 L, its emulated ND-5000). Probes in
`tools/image/nd500-probes/`: G321G and G321H (PLANC-500 G, MONITOR_CALL), G321J.s (G321H made by
our `planc`, the two MONITOR_CALLs changed by hand into direct `call 0xf80000d1,$3,...`, linked
with our `ndlink` and PLANC-LIB). The area is filled with 055132B halfwords before each call.

**Through MONITOR_CALL (the Monitor Call Package) 321B never reaches SINTRAN III.** G321G
(function, area, length) and G321H (function, user, area; and function, user, descriptor) took
the error return with ERRCODE 37777777776B (-2) and wrote nothing, as user LANE2 and also as
SYSTEM after a User Environment log-in. The package refuses 321B itself, as it refuses 432B
(`moncall-503b-432b-327b-2026-12-01.md`). So G321F's -2 (ndmonlib M33) is the package's too.

**WP-500-N08's form** (disassembly of its PSEG with `nd500-dis`, 0x0809D697..0x0809D6EE): it first
asks MON 312B whether 321B exists (0 -> it fills the area with zeros itself), then
`call 37000000321B, 3, function, user, b.34` where b.34 holds the byte count (48) and b.38 the
area address: a descriptor [count:4][address:4]. On K set it returns K set. Its caller at
0x0809D42C passes function 1, user 0, 24 halfwords.

**Direct call, G321J** (`G321J-lane2.txt` next to the probe has both transcripts):

| case | plain log-in as SYSTEM (ND5000.IMG, no UE) | SYSTEM after a UE log-in (USER-ENV-C02.IMG copy) |
|---|---|---|
| A: function 1, user 0, the area itself | error, ERRCODE 153B, nothing written | the same |
| B: function 1, user 0, descriptor count 48 | no error, 24 halfwords of 0 | no error; halfword 11B 10671B, 13B 407B, 16B 6, 24B 54127B, others 0 |
| C: as B, count 10 | 5 halfwords of 0 | 5 halfwords of 0 |
| D: as B, user 1 | as B | as B |

Nothing was written after the counted bytes in any case. Halfword 16B = 6 has bit 1 set after the
UE log-in and 0 without it: the bit WP-500 tests. The 153B of case A is ILLEGAL ADDRESS REFERENCE IN
MONITOR CALL (the area's first word taken as the descriptor; inference).

ndmonlib 5c8b992 (BUGS.md M42) now copies the session's UEDAT for function 1 in this form; a shell
user has no UE log-in, so the record is all 0. Functions 2 to 8 from the ND-500 were not measured;
they keep the old answer (no error, nothing done) and are open in M42.

Not done in this round: WP-500 in the nd500x shell with the fix, compared with lane 2; the WP-500
session after a UE log-in (DOMAIN-USER on the UE pack holds 256 files, the most a user can have,
so WP-500-N08's files could not be put there, and no file was removed to make room); the Profile
Manager; NDInsight.

## 6. MON 321B function 2 and the edges, from the ND-500, measured on lane 2

Who and where: the nd-lang session, lane 2 (nd100x, SINTRAN III VSX/500 L, its emulated ND-5000). Probes in
`tools/image/nd500-probes/`: G321K, G321L and G321M (`.PLNC` made with our `planc`; in the `.s` the
MONITOR_CALLs are changed by hand into direct `call 0xf80000d1,$3,fn,user,descriptor`, linked with
our `ndlink` and PLANC-LIB). Transcripts: `G321KLM-lane2.txt`. Each write puts a pattern in the area
(halfword k = base + k), each read fills the area with 055132B first.

Runs: ND5000.IMG as SYSTEM and as LANE2 (a user without SYSTEM rights), and a copy of
USER-ENV-C02.IMG as SYSTEM after a User Environment log-in. **All three gave the same answers.**

| what | answer |
|---|---|
| function 2, user 0, count 48 | no error; the 24 halfwords stored, function 1 gives them back; the area not written |
| function 2, count 10 | 5 halfwords stored, the rest of the record kept |
| function 2, user 1 | as user 0 |
| function 2 or 1, user 2 or 3 | error, ERRCODE 311B THE SPECIFIED DEVICE IS NOT A TERMINAL, nothing read or written |
| function 1, user -1 | error, ERRCODE 127B FILE NUMBER OUT OF RANGE, nothing written |
| function 2, the area itself (no descriptor) | error, ERRCODE 153B, nothing stored |
| count 0 (function 1 or 2) | no error, nothing moved |
| count 50 or 37777777777B (function 1 or 2) | no error, 48 bytes moved: the count is unsigned and cut at 48 |
| function 1, count 9 | exactly 9 bytes written |
| function 2, count 9 | bytes 0 to 8 stored, the low byte of halfword 4 kept |
| function 2, count 1 | the high byte of halfword 0 stored, its low byte became 0 |

The two odd-count writes do not fit one rule, so ndmonlib stops by name on them. The user number is
taken as a logical device number (the ND-100 worker sends a T other than 0 and 1 through LOGPH;
inference from the 311B and 127B texts).

Who calls the other functions (nd500-dis of the DOM and PSEG files): every ND-500 program with a
321B call (NC-A06, LINKER-B01, PLANC-500-G00, WP-500-N08, FORTRAN-500-K02, LINKAGE-LOAD-H02,
CAT-CAT5-B06, FILE-COMPARE, AUTOMAKE-500-C00, CONVERT-DOM-A03, LED-NEW, LED-FORTRAN-A01) has it once,
in the same library routine, and every call of that routine passes function 1 or 2, user 0,
48 bytes. On the ND-100 side, of the User Environment programs only UE-MENU-C00:PROG calls other
functions: 153321B after SAA 10, SAA 7, SAA 1, SAA 2 (functions 8, 7, 1, 2). Functions 3 to 8 stay
not measured and stop by name.

Note for running on the UE pack: `ND` gave "ND-500(0) reserved for special use" for about 30 s after
the last boot report; a retry then gave the ND-5000 prompt. SYSTEM on that pack needs more pages
(`ndtool --quotaadd`) before three probe domains fit, or the boot batch stops with "No more pages
available for this user".

ndmonlib 5a26937 (BUGS.md M42), on origin under e1fd11f, builds this. In the nd500x shell with it,
NC-A06 (compile of HW.C) and LINKER-B01 (OPEN-DOMAIN, LOAD, CLOSE, EXIT) each ran 321B function 1
then function 2 and went on. Open: HW2, linked in that run, exited after one instruction without
printing; not looked into.
