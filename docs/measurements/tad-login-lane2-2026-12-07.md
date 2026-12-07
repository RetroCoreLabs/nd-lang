# Log-in through a TAD on lane 2, and what TADADM and the TAD datafield do (2026-12-07)

Step 1 of sintranx `src/docs/plan-tadadm-cosmos.md` (sintranx 07c327f). Measured by Claude for the owner on
lane 2: SINTRAN III VSX/500 L (prints "RETROCORE EMULATED L") on nd100x 1.0.22, a private copy of
`ND5000.IMG` with `(SYSTEM)COS-CONN-TO-E02:PROG` added from NDInsight `SINTRAN/XMSG/`. No real ND hardware.
XMSG kernel M (XMSG-COMMAND says "Release M"). TADADM on the pack: version L, revision 00.

How it was read:

- console: `tools/image/nd-session.sh`, user SYSTEM on terminal 1;
- SINTRAN's own view: `SINTRAN-SERVICE-PROGRAM` `OCTAL-DUMP SEGMENT,<seg>,<lo>,<hi>,` and
  `DUMP-RT-DESCRIPTION TADAD,MEMORY,`. This L build has **no** `DUMP-DATAFIELD` command ("NO SUCH COMMAND");
- the TAD datafields: the nd100x DAP debugger (`--debugger-no-pause`), physical memory reads;
- the XMSG calls of level-1 programs: `ND100X_GUEST_MON_TRACE=1`. SINTRAN's level-10 TAD driver is not a
  level-1 program, so its own XMSG calls are NOT in the trace; what it sends is seen where CONNECT-TO reads it.

XMSG system: the pack defines none. Before each run: `XMSG-COMMAND`, `DEFINE-LOCAL-SYSTEM 100`,
`DEFINE-REMOTE-NAME 100,LANE2,100` (memory only).

## 1. Why ESCAPE gave "SYSTEM UNAVAILABLE"

**Cause: the system was set unavailable (SINTRAN's flag UNAFL is non-zero). Measured.**

| Step | UNAFL (segment 23, word 004107B) | ESCAPE on the TAD |
|---|---|---|
| after boot | 000001 | "SYSTEM UNAVAILABLE", then CONNECT-TO prints "DISCONNECTED" |
| after `@SET-AVAILABLE` | 000000 | the SINTRAN banner and `ENTER`; log-in as SYSTEM works |

- The address is `UNAFL=004107` in NDInsight `SINTRAN/NPL-SOURCE/SYMBOLS/L07/SYMBOL-1-LIST.SYMB.TXT`.
  That it is the same word on this build: measured, `SET-AVAILABLE` changed exactly that word from 1 to 0.
- The log-in code tests it: `IF UNAFLAG><0 AND RTRES><"STSIN" GO ESUNA % SYSTEM UNAVAILABLE.`
  (NDInsight `SINTRAN/NPL-SOURCE/NPL/RP-P2-MONCALLS.NPL` line 2427). The manual: `SET-UNAVAILABLE` stops
  log-in on every terminal except terminal 1 (ND-60.128.5, around line 9361). Terminal 1 is why the
  console log-in always worked.
- Which command sets it on this pack: NOT MEASURED (NDInsight `SINTRAN/XMSG/DOC/BRINGUP-ORDER-AND-TRAPS-2026-08-18.md`
  names the COSMOS start mode file's `@SET-UNAVAILABLE` on another pack).
- **Not the cause** (measured): background programs. `BACKGROUND-ALLOCATION-UTILITIES` `DISPLAY` lists
  TADs 768-777 as FREE with dynamic allocation YES, and `FREE-BACKGROUND-PROGRAMS` lists BAK02-BAK34.
  Even in the failing case a background program was attached: DBPROG became 023365B (table below, column C).
  The TAD's RT description and TAD enabling were therefore not the problem either: `@TADADM` showed every
  TAD `Enab`, and the bind succeeded.

## 2. The log-in, step by step

Console of the SYSTEM session (terminal 1), second connection:

```
@COS-CONN-TO-E02
C-T: CONNECT-TO LANE2
=== CONNECTION ESTABLISHED ===
    (REMOTE AND LOCAL SYSTEMS ARE THE SAME)
    TAD LOGICAL UNIT NO: 769
    LOCAL CHARACTER IS : 0 (ascii value)
    (Allowed idle time: 1 minute)
<ESCAPE>
 09.38.17     16 DECEMBER   1988
 SINTRAN III - VSX/500 L
--- RETROCORE EMULATED L ---
ENTER SYSTEM
PASSWORD:
OK
(Allowed idle time: 30 minutes)
R@WHO-IS-ON
          1  SYSTEM
===>    769  SYSTEM
        670  SYSTEM
R@TERMINAL-STATUS 769
    769 SYSTEM           COMMAND      0     0
R@LOGOUT
--EXIT--
    (incomplete: the date line before --EXIT-- is missing here; the raw bytes are in
     tad-logout-lane2-2026-12-08.md section 3)
(Allowed idle time: 1 minute)
<NUL, the local character>
-- DISCONNECTED FROM: LANE2 --
Returning to: LANE2 , as user: SYSTEM
@STOP-TADADM
@TADADM
---- NOT POSSIBLE ---
TADADM has not been started.
```

- The second connection got 769, not 768: TADADM hands out TADs round-robin (fits FindFreeTadOfType,
  NDInsight `SINTRAN/TAD/TADADM-CARVE.md` section 5a2).
- The prompt on the TAD is `R@`.
- `@TADADM` while logged in: `769/  0  BAK03 Enab      11 -     10      1 SYSTEM           <local>`
  (RESERV = the background program BAK03, PORTNO 11, partner PORTNO 10, TERMNO 1, user SYSTEM).
- The NUL (local character 0) made CONNECT-TO send DISCONN (type 09) and leave, measured in the trace.
- After STOP-TADADM, TADADM closes its port (XFCLS on port 11B) and then goes on looping XFDUM and
  MON 104B; its RT description STATUS went from 2B to 20002B. It does not end (as on 2026-12-06).

## 3. The TAD datafield before and after each step

Physical addresses, read by DAP. TAD 768: input datafield word 0 (TDRADDR) at physical word 2F425h, output at
2F457h. TAD 769: 2F4A5h and 2F4D7h. Found this way (READ, then checked by the values): TADADM's read
routine at 110006B takes, when bit 11 of word 3 (TYPRING) is set, the physical address from words -4 and -3
of the resident datafield (T := word -4 shifted right 6, X := word -3 plus the offset, then LDATX). For 768
those words are 000275B and 172045B (segment 23 at 061203B); the word read there holds 061207B, its own
resident address, so TDRADDR checks. Field names: M release information ND-860230-7A, pages 87-89
("TAD input/output data field - non-DPIT part"). A `*` marks a field that changed. Columns:

- A: TAD 768 before START-TADADM (the same after START-TADADM, nothing changed);
- B: 768 after CONNECT-TO, system unavailable;
- C: 768 after ESCAPE gave SYSTEM UNAVAILABLE and the disconnect;
- D: 769 after SET-AVAILABLE, CONNECT-TO and ESCAPE (`ENTER` on the screen);
- E: 769 logged in as SYSTEM;
- F: 769 after LOGOUT, still connected;
- G: 769 after the disconnect.

Input datafield (fields that are 0 in every column are left out unless named):

| disp | field | A | B | C | D | E | F | G |
|---|---|---|---|---|---|---|---|---|
| -45B | TINFO | 000000 | 000000 | 000000 | 000000 | 000000 | 000000 | 000000 |
| -22B | TMPBUF * | 000000 | 161621 | 000000 | 000000 | 161632 | 000000 | 000000 |
| -21B | TADTYP | 000000 | 000000 | 000000 | 000000 | 000000 | 000000 | 000000 |
| -20B | BRECST * | 000000 | 000000 | 000000 | 000001 | 000001 | 000000 | 000000 |
| -16B | CESCP | 000033 | 000033 | 000033 | 000033 | 000033 | 000033 | 000033 |
| -14B | NOBUFF | 000003 | 000003 | 000003 | 000003 | 000003 | 000003 | 000003 |
| -13B | FBSIZ | 000410 | 000410 | 000410 | 000410 | 000410 | 000410 | 000410 |
| -12B | DFLAG * | 000000 | 000000 | 000000 | 000040 | 000040 | 000000 | 000000 |
| -11B | ECHOTAB * | 006510 | 006510 | 006510 | 006520 | 006520 | 006510 | 006510 |
| -10B | BRKTAB * | 006420 | 006420 | 006420 | 006430 | 006430 | 006420 | 006420 |
| -7B | LAST * | 000000 | 000000 | 000033 | 000033 | 000215 | 000215 | 000215 |
| -6B | TMSUB | 003550 | 003550 | 003550 | 003550 | 003550 | 003550 | 003550 |
| -3B | PORTNO * | 000000 | 000013 | 000000 | 000013 | 000013 | 000013 | 000000 |
| -1B | DRIVER * | 000000 | 076171 | 075526 | 077246 | 077246 | 075714 | 075526 |
| 0B | TDRADDR * | 061207 | 061207 | 061207 | 061235 | 061235 | 061235 | 061235 |
| 1B | XDFOPP * | 061222 | 061222 | 061222 | 061250 | 061250 | 061250 | 061250 |
| 2B | XMXMRET * | 000000 | 075522 | 076760 | 075522 | 075522 | 075522 | 076760 |
| 3B | TYPRING | 114020 | 114020 | 114020 | 114020 | 114020 | 114020 | 114020 |
| 4B | CURMES * | 000000 | 000000 | 000000 | 000000 | 000000 | 000001 | 000001 |
| 5B | OSVTPN * | 000000 | 046004 | 046004 | 046004 | 046004 | 046004 | 046004 |
| 6B | BRCOUNT * | 000000 | 000002 | 000004 | 000004 | 000013 | 000042 | 000042 |
| 7B | IOTRANS | 122135 | 122135 | 122135 | 122135 | 122135 | 122135 | 122135 |
| 10B | STDEV | 003550 | 003550 | 003550 | 003550 | 003550 | 003550 | 003550 |
| 11B | SETDV | 117205 | 117205 | 117205 | 117205 | 117205 | 117205 | 117205 |
| 12B | DFOPP * | 142127 | 142127 | 142127 | 142327 | 142327 | 142327 | 142327 |
| 13B | DERROR | 000000 | 000000 | 000000 | 000000 | 000000 | 000000 | 000000 |
| 14B | BUFFID * | 000000 | 000000 | 000000 | 000000 | 000000 | 161616 | 000000 |
| 15B | TDTAFI * | 000000 | 000007 | 000007 | 000007 | 000007 | 000007 | 000007 |
| 16B | TDTALA * | 000000 | 053321 | 053321 | 053321 | 053541 | 053761 | 053761 |
| 17B | TDBTPT * | 000000 | 000023 | 000023 | 000023 | 000007 | 000015 | 000015 |
| 20B | XRSA * | 000000 | 000003 | 000003 | 061235 | 061235 | 061235 | 061235 |
| 21B | LRSA * | 000000 | 000000 | 000000 | 033157 | 033157 | 044606 | 044606 |
| 22B | BSTATE * | 000000 | 000000 | 000000 | 000011 | 000001 | 000000 | 000000 |
| 23B | REMBYT * | 000000 | 000000 | 000000 | 000000 | 000000 | 177777 | 177777 |
| 24B | DBPROG * | 000000 | 000000 | 023365 | 023413 | 023413 | 023413 | 023413 |
| 42B | FLAGB * | 000000 | 000040 | 100040 | 000042 | 000042 | 000040 | 100040 |

Output datafield:

| disp | field | A | B | C | D | E | F | G |
|---|---|---|---|---|---|---|---|---|
| -7B | LAST * | 000000 | 000000 | 000012 | 000240 | 000300 | 000012 | 000012 |
| -6B | TMSUB | 116102 | 116102 | 116102 | 116102 | 116102 | 116102 | 116102 |
| -5B | TMR * | 000000 | 000000 | 177776 | 177775 | 177775 | 177775 | 177776 |
| -4B | TTMR | 177775 | 177775 | 177775 | 177775 | 177775 | 177775 | 177775 |
| -3B | RPORT * | 000000 | 022467 | 022467 | 022505 | 022505 | 022505 | 022505 |
| -2B | PRTN1 * | 000000 | 000144 | 000144 | 000144 | 000144 | 000144 | 000144 |
| -1B | PRTN2 * | 000000 | 002467 | 002467 | 002505 | 002505 | 002505 | 002505 |
| 0B | TDRADDR * | 061222 | 061222 | 061222 | 061250 | 061250 | 061250 | 061250 |
| 1B | XDFOPP * | 061207 | 061207 | 061207 | 061235 | 061235 | 061235 | 061235 |
| 2B | NOBDIS * | 000000 | 000000 | 000033 | 000173 | 000205 | 000005 | 000005 |
| 3B | TYPRING | 114020 | 114020 | 114020 | 114020 | 114020 | 114020 | 114020 |
| 5B | POOLL1 * | 000000 | 000007 | 000007 | 000007 | 000007 | 000007 | 000007 |
| 6B | (POOLL1, 2nd word) * | 000000 | 053321 | 053541 | 053761 | 053321 | 053321 | 053321 |
| 7B | IOTRANS | 122017 | 122017 | 122017 | 122017 | 122017 | 122017 | 122017 |
| 12B | DFOPP * | 142045 | 142045 | 142045 | 142245 | 142245 | 142245 | 142245 |
| 14B | BUFFID * | 000000 | 000000 | 000000 | 161632 | 161632 | 161632 | 000000 |
| 15B | TDTADDR * | 000000 | 000007 | 000007 | 000007 | 000007 | 000007 | 000007 |
| 16B | TDTALA * | 000000 | 053321 | 053321 | 053541 | 053541 | 053541 | 053541 |
| 17B | TDBTPT * | 000000 | 000004 | 000004 | 000004 | 000004 | 000004 | 000004 |
| 20B | (XRSA) * | 000000 | 000000 | 061222 | 061250 | 061250 | 061250 | 061250 |
| 21B | (LRSA) * | 000000 | 000000 | 033077 | 033077 | 033077 | 033077 | 033077 |
| 44B | (reserved) * | 000000 | 177777 | 177777 | 000001 | 000001 | 000000 | 000000 |
| 45B | CURECST * | 000000 | 177777 | 177777 | 000001 | 000001 | 000000 | 000000 |
| 46B | REMSIZ * | 000000 | 000404 | 000404 | 000404 | 000404 | 000404 | 000404 |

What the columns show (measured; the meaning of a bit is only as far as the table name goes):

- **Bind (B, D):** PORTNO = 13B on both connections (`@TADADM` prints it as 11); the output datafield's PARTNER (PRTN1, PRTN2) = system 144B (100) and CONNECT-TO's port
  magic number, RPORT its hashed form; NOBUFF stays 3, FBSIZ 410B; FLAGB bit 5 (40B) set; OSVTPN 046004B.
- **The background program is attached at ESCAPE** (C, D): DBPROG 023365B on the first connection,
  023413B on the second; `@TADADM` names it BAK03 on the second. DBPROG stays set after log-out and
  disconnect.
- **Log-in** (E): FLAGB bit 1 (2B) set while logged in; BSTATE 11B at the ENTER prompt, 1B logged in,
  0 after log-out. DFLAG 40B from ESCAPE until log-out.
- **Disconnect** (C, G): PORTNO back to 0, FLAGB bit 15 set (100040B), output BUFFID cleared.
- TADTYP is 0 on these TADs (`@TADADM` TYP 0); TINFO (-45B) stayed 0 in every step.

## 4. TADADM's own memory (segment 36, `OCTAL-DUMP SEGMENT,36,...`)

The L build differs from the M one the carve used: the 22B test is at **114163-114164** (`LDA ,B 1`,
`SAT 22`), the message is read with XFREA at 114112-114117 into **111671B** (word 114213 = 111671),
and the 0600 check (`LDA ,B 2` against the template) is at 114125-114127. 111662B in L is inside a text.

| Address | Before START | After START | Logged in (after one connect to 769) | After STOP |
|---|---|---|---|---|
| 110416-110421 | 075330 075420 076573 076741 | same | same | same |
| 110424 | 0 | 1 | 1 | **0** |
| 110425-110436 (TAD table) | all 0 | 061207 061235 061263 061311 061337 061365 061413 061441 061467 061515 | same | same |
| 110565-110567 | 0 0 0 | 12 0 0 | 12 1 2 | 12 1 2 |
| 110570-110574 | 0 ... | 11 144 "LANE2'" | same | same |
| 110612-110615 | 0 0 0 0 | 0 0 0 0 | 15 144 2505 22505 | same |
| 111671-111677 (message buffer) | 0 | 0 | 0 11 3000 15400 16001 377 0 | (not read) |

- 110416-110421 are SINTRAN's TAD driver entries: `INIBD=075330`, `INISN=075420`, `STOTA=076573`,
  `BDDSC=076741` (L07 `SYMBOL-2-LIST.SYMB.TXT` lines 3251-3259). TADADM passes INIBD as D in its XFP2M
  call for the TAD (trace below). How the words get there: NOT MEASURED (they were already set before START).
- 110424 is set while TADADM runs and cleared by STOP-TADADM (measured; its name: NOT KNOWN).
- 110570-110574: port 11B, system 144B (100), the name `LANE2'`.
- 110612-110615 after the connect: byte count 15B (13), the sender's system 144B and magic number 2505B /
  hashed 22505B.
- The buffer at 111671 holds CONNECT-TO's connect request, as read: `00 00 | 00 09 | 06 00 1B 00 1C 01 00 FF 00`.

## 5. The open TADADM fields

- **Word B+1 tested against 22B (L: 114163):** measured on this connect it is **11B (9)**, the length of
  the element chain CONNECT-TO sends (`06 00 | 1B 00 | 1C 01 00 | FF 00`). So the short form, not 22B,
  and TADADM chose a free TAD itself (769). The full 18-byte form (with 7LUN and 7PASS) was not sent by
  CONNECT-TO E02 here, so the 22B branch itself: NOT MEASURED. TADADM's own full-form template is at
  112674-112705: `06 00 1B 00 1C 01 00 00 0B 02 00 00 11 02 00 00 FF 00` (READ in the dump).
- **Field -45B:** in the M release information it is `TINFO`, "various information bits for terminal"
  (page 87). TADADM's write of 0 there: on this run TINFO was 0 before and after every step (measured), so
  the write changed nothing that could be seen.
- **Type bytes** (first byte after the 4-byte header of a TAD message; the driver side is read where
  CONNECT-TO receives it). Seen on this run, besides 06/07/09/28 (`28` is hex 0x28 = 40, the user/system
  record, see below):

| Byte | Sent by | When |
|---|---|---|
| 18h | TAD driver -> CONNECT-TO | first letter after the bind (`00 00 00 02 18 00`); CONNECT-TO also sends `18 00` as its "ready for more" after each full 261-byte data letter |
| 0Ch | CONNECT-TO -> driver | right after 18h: `0C 01 08 0D 02 00 00 0F 01 1B 1F 03 4C 01 04` (elements 0C, 0D, 0F (=1B, ESC), 1F) |
| 26h | CONNECT-TO -> driver | `00 00 00 02 26 00`, after 0Ch |
| 08h | CONNECT-TO -> driver | ESCAPE typed |
| 20h | driver -> CONNECT-TO | answer to 08h |
| 16h / 17h | driver 16h, CONNECT-TO answers 17h | twice after the escape |
| 00h then 01h elements | driver -> CONNECT-TO | data letters: `00 04 03 01 ...` then `01 <len> <text>`; text elements 01, end/status elements 13h, 02h, 0Eh |
| 01h | CONNECT-TO -> driver | typed input: `01 <len> <bytes>` (as traced: `01 07 53 59 53 D4 C5 4D 8D` = "SYSTEM" CR, bit 7 set on some bytes) |
| 21h | CONNECT-TO -> driver | after a data letter that asks for input |
| FCh | TADADM -> CONNECT-TO | header-only XFWHD message after the log-in; CONNECT-TO answers with the 67-byte 28h record |
| FDh | TADADM -> CONNECT-TO | header-only XFWHD message after ESCAPE and after log-out |
| 09h | CONNECT-TO -> driver | DISCONN, after the local character |

Their names (beyond ESCA, DCON etc. listed in the J driver source): NOT MATCHED here; the J/L driver names
are in NDInsight `SINTRAN/TAD/TADADM-CARVE.md` section 5a.

## 6. The XMSG messages (trace, second connection)

P = the caller (CONNECT-TO runs at 120xxx, TADADM's XMSG routine is at 113357). Function numbers from
NDInsight `SINTRAN/XMSG/xmsg-constants.json`.

1. CONNECT-TO XROUT service 45h: writes `00 45 00 00`; XROUT answers `00 00 00 0E 01 04 00 64 00 01 FE 05 "LANE2" 00`.
2. CONNECT-TO XSLET to XROUT (XFSND 003014B): `00 41 00 11 FF 07 "*TADADM" 00 FE 05 "LANE2"`.
3. XROUT forwards it to TADADM (XFSND 105014B from XROUT's side, D = TADADM's port).
4. TADADM: XFRCV (type 2, routed) then XFMST, then answers with 12 bytes
   **`00 41 00 08 01 02 00 00 02 02 00 0A`** (XFSND plain to the sender): busy 0, free 10 (0Ah) - the
   free/busy count of the carve, here measured.
5. CONNECT-TO reads 2 bytes (`00 41`), then sends the connect request to TADADM (XFSND 001014B):
   `00 00 00 09 06 00 1B 00 1C 01 00 FF 00`.
6. TADADM: XFRCV (type 1), XFMST, XFREA 13 bytes into 111671, **XFP2M with A = 13B (port 11), D = 075330 (INIBD),
   X = B = 061235 (TAD 769's datafield)**, then XFWRI and XFSND of its answer, 28 bytes:
   **`00 00 00 18 00 07 05 00 00 64 05 E2 1F 03 4C 00 00 00 0B 02 03 01 15 02 01 08 FF 00`**
   (7CORS: system 64h, port 05E2h; 1F element `03 4C 00 00 00`; 7LUN `03 01` = 769; element 15h `01 08` =
   264 = FBSIZ 410B; FF 00).
7. The driver's first letter `00 00 00 02 18 00` reaches CONNECT-TO.
8. After the log-in, TADADM: XFM2P (A 144B, D 2505B = CONNECT-TO's port), XFGET, XFSCM, XFWHD (2 bytes),
   XFSND 121014B (XFSEC+XFHIP+XFWTF) -> CONNECT-TO reads `00 00 00 02 FC 00` and sends TADADM (to TADADM's
   second port, 14B, opened for the `@TADADM` command) the 67-byte record
   `00 00 00 3F 28 00 0A 21 "LANE2'" 00.. 0B 02 00 01 10 11 "SYSTEM'" 00.. FF 00`: system name, 7LUN 0001
   (TERMNO 1), user name. TADADM reads it with XFRCV+XFWTF (100015B), XFREA, XFREL, XFM2P. This is where
   `@TADADM` gets USER and SYSTEM.
9. Log-out: TADADM again XFM2P, XFGET, XFSCM, XFWHD, XFSND 121014B -> CONNECT-TO reads `FD 00`.
10. Disconnect: CONNECT-TO `00 00 00 02 09 00`, XFREL, XFDCT.

The traffic between the TAD driver port and CONNECT-TO in between is in section 5 (type bytes). The
driver's own calls are not traced.

## 7. What sets the number of TADs

- **TADADM counts what SINTRAN has, it has no number of its own (READ in the L image, 113172-113224):** it
  loops X from 001400B to 001537B (words 113276, 113277: 768 to 863), calls SINTRAN's routine at 010376B
  (the word at 110411; `LOGPH=010376`, L07 `SYMBOL-1-LIST.SYMB.TXT` line 6244 - logical number to
  datafield), and stores every non-zero answer in its table at 110425 + (X - 768). Measured result: ten
  entries, 061207B upward in steps of 26B (L07 has `NTADD=000026`, line 7186; that it is the TAD datafield
  size: NOT VALIDATED).
- **SINTRAN has as many TADs as its generation built:** each TAD is one generated entry
  (`"-8BACS BADnn;BBP TADnn` and `TADnn, 0;1100;...` in NDInsight `SINTRAN/NPL-SOURCE-2/NPL-CLEAN/03-SIN3-GEN.NPL`
  lines 444-491). A single count parameter: NOT FOUND. On lane 2 `BACKGROUND-ALLOCATION-UTILITIES DISPLAY`
  lists TADs 768-777.

## 8. Still open

- Which command sets SYSTEM UNAVAILABLE on this pack at boot.
- The 22B (full-form) branch: needs a caller that sends 7LUN and 7PASS.
- The names of type bytes 0Ch, 16h, 17h, 18h, 20h, 21h, 26h, FCh, FDh against the driver source.
- The meaning of TADADM's word 110424 (set while running) and how 110416-110421 are filled.
- The TAD driver's own XMSG calls (level 10, not in the guest trace).
- Who opens the TAD's port 13B (INIBDR opens one when PORTNO is 0, J source) and why both connections got 13B.
