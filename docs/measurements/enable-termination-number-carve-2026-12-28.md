# ENABLE-TERMINATION-HANDLING: how L07 reads the terminal number (carve notes, MON lane high, 2026-12-28)

Why: the SIBAS E10 install on sintranx m36 stops on `ENABLE-TERMINATION-HANDLING BACKGROUND,36D,USER-BREAK`. Boot
627 (row MHR-RTWS0, terminal 1, SYSTEM) gave the own-terminal answers for 36D: `NO TERMINATION DEFINED!` with nothing
defined, `USER-BREAK TERMINATION ENABLED` with a termination defined. The older measurement (nd-lang round19, TSL3)
gave `NO BACKGROUND PROGRAM DEFINED!` for `BACKGROUND,9999`. Row MHR-ETHN (boot 690) asks 1D, 1, 36, 36D and 3777D.
These notes are what the carve shows so far, to check 690 against. Nothing here is built.

Source: NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/003-S3CP.dis` and `003-S3CP.ghidra-symbols.txt`
(hex addresses). No NPL source of ENTRM was found in NDInsight or ndmonlib.

## ENTRM (076450B) and DITRM (076452B)

- The command table (`command-processor/cmdtable-L07.generated.md` row 110) gives ENABLE-TERMINATION-HANDLING at
  ENTRM 076450B. ENTRM sets A := 1 and DITRM (076452B) A := 0; both go on at 076453B. The flag value is kept in
  B-171 (076455B).
- 076456B-076460B: A := 0, `JPL I` the word at 076611B (037045B, RBGUF), then `JMP I ,B -36` on its normal return.
- 076461B-076520B: the first parameter (RT or BACKGROUND). B-176 := A. A not 0 goes to 076521B (the background
  path, by the order of the code; NOT VALIDATED which value means which).
- 076521B-076522B: A := the word at 076623B (033336B, X130S: by its use, the text of the question `TERMINAL NUMBER:`,
  NOT VALIDATED), then `JPL I` the word at 076624B: 035705B, **AGPAR**. So the terminal number is read by AGPAR, the
  command processor's shared parameter reader.
- 076523B-076534B, after AGPAR:
  - A := B-147, stored in B-172; T := B-147; `SKP IF DA UEQ ST` with A and T loaded from the same word. Read as it
    stands, that test is always true. So either B-147 is changed between the two loads (it is not, in these
    instructions), or the compare is meant for another register. This is NOT understood yet.
  - Then A := B-141, T := 2, `SKP IF DA LST ST`: if B-141 is 2 or more, `JMP I` the word at 076612B (076776B, the error
    exit used elsewhere in ENTRM). What B-141 holds (the number of parameters? the kind?) was not read.
- 076535B-076540B: A := B-172, then `JPL I` the words at 076625B (010376B, no name in the symbol list) and 076626B
  (037572B, CHTER). By its name CHTER checks the terminal (GUESS, NOT VALIDATED). Its returns go to 076537B, 076540B
  (`JMP I` 076627B = 076762B) and 076541B.
- 076541B on: the number is kept in B-173 and looked up (`LDX ,B -173`, `JPL I` 076630B = 040117B, MBDYN). Its normal
  return sets B-200, steps B-170 and loads 25B into B-175 (a code); the skip return goes to 076553B.

## AGPAR (035705B)

- Three entries: 035705B (B-166 := 0, B-167 := 1), 035713B (B-166 := 2) and 035720B (B-166 := 0, B-167 := 0). Each
  saves L with `JPL I ,B -37`. Then B-142 := A (the question text), B-144 := 0, B-170 := 0, and `JPL I` 036000B and
  036001B (words not read).
- 035751B-035761B: if B-167 is not 0, it compares the character in A with 15B (CR) and 54B (comma).
- The number reader itself follows in AGPAR's code at 036012B (next section).

## The number reader (036012B-036103B, inside AGPAR's code; added 2026-12-28)

AGPAR's address words at 036000B-036011B and the reader's at 036203B-036211B name the helpers it uses: CREAD 027222B
(reads one character; 036000B and 036204B), O1REA 027235B (036005B, 036203B), BACK 027314B (puts the character back;
036205B), SCAB 027321B (036003B). Names from `command-processor/command-calls-L07.generated.md` and the symbol list.

The reader, instruction by instruction:
- 036012B-036016B: `JPL I` O1REA; B-174 := A; B-200 := 0, B-177 := 0, B-170 := 0.
- 036017B-036027B: CREAD. A minus sign (55B) sets B-176 := 1; any other first character is given back (BACK) and
  B-176 := 0.
- 036030B-036054B, the digit loop: CREAD, the character kept in B-175, A := character - 60B.
  - A negative, or above 9 (`SAT 11`, `SKP IF DT GRE SA`), ends the loop (036055B).
  - A digit above 7 (8 or 9) steps B-170 (`MIN ,B -170` at 036042B): "a digit that is not octal was seen".
  - Two values are built side by side: **B-200 := B-200 * 10B + digit (octal)** and **B-177 := B-177 * 12B + digit
    (decimal)**.
- 036055B-036066B: the character that ended the loop. If it is `D` (104B) or `B` (102B) it is kept in B-174 as the
  suffix; any other character is given back (BACK).
- 036067B-036103B, the value:
  - **suffix D: the decimal value (B-177).**
  - otherwise (suffix B or none): if B-170 is not 0 (an 8 or a 9 was seen), it goes to 036240B. That is an error path
    (`LDA 27`, then codes from 036242B), and its text was not read. Otherwise **the octal value (B-200)**.
  - B-176 set (the minus sign): the value is negated (`RADD AD1 CM1`, two's complement).
  - Then to 036157B (B-200 := the value).

So by the code: `36D` is 36 decimal, `36` and `36B` are 36 octal (30 decimal), and `9999` (no D) takes the error path at
036240B. The old measurement gave `NO BACKGROUND PROGRAM DEFINED!` for `BACKGROUND,9999`, so that text may be what
this error path leads to (GUESS, NOT VALIDATED; 036240B onwards was not read to the text).

## The B-147 self-compare in ENTRM (076523B-076527B)

- 076523B `LDA ,B -147`, 076524B `STA ,B -172`, 076525B `LDT ,B -147`, 076526B `SKP IF DA UEQ ST`. There is no
  instruction between the two loads that changes B or B-147, so in this code A and T are always equal and the skip is
  always taken (to 076530B, the B-141 test).
- The disassembly has no other reference to 076523B-076525B (searched the whole of `003-S3CP.dis`), so nothing in
  S3CP stores into these words. Whether another segment patches them at run time was not checked; reading the three
  words in memory on lane 2 (any boot, a debugger read of 076523B-076526B through the page table that runs S3CP) would
  settle it.
- So, as the code stands, the own-terminal test is not here: B-147 is compared with itself, and the number AGPAR read
  goes on to CHTER and MBDYN (076535B on). Where the "own terminal" answer comes from is still to be found, in CHTER
  (037572B) or MBDYN (040117B).

## What 690 should be read against

- If 36D, 1D and 3777D all give the own-terminal texts while 9999 (no D) gave `NO BACKGROUND PROGRAM DEFINED!`, the
  D suffix matters to this reader, and the number with D is not taken as a terminal number in the way a plain
  number is. That reading is a GUESS until 690 and the number reader are both read.
- If 36 (octal) and 36D answer differently, the default base and the suffix are both in play.

## CHTER, MBDYN and the error path (read from 003-S3CP.dis, L07)

All of this is read from the carved code only. Nothing here has been run, so it is NOT VALIDATED
until a lane-2 boot shows it.

- **CHTER, 037572B.** It starts with the usual entry (save L, call through B-37). It calls 037603B's
  routine and 037604B's routine through pointers, then at 037611B tests A (JAF), compares with 62B
  (037612B-037613B), and on one path loads 56B and calls through B-35, then compares with 1
  (037622B-037623B) and on equal calls 037677B with A = 123B. Which of these paths picks the own
  terminal could not be told from the code alone; the words 037603B and 037604B hold the targets and
  those routines have not been read.
- **MBDYN, 040117B.** After the entry it calls CREAD (027222B) in a loop at 040131B-040137B that
  skips spaces (40B), counting them in X. A carriage return (15B, test at 040140B-040142B) ends the
  field. With X zero it calls BACK (027314B); otherwise BACK too (both 040144B and 040145B go to
  040152B), then it reloads B-200 and calls 035720B (040153B), which is not yet named. So an empty
  field (only CR) is seen here, and this is the best place found so far for "no number = own
  terminal". NOT VALIDATED: the routine at 035720B has not been read.
- **Error path, 036240B.** `LDA 27` and `LDA 11` are loads from memory relative to P, not fixed
  values (a first reading on this page took them as error numbers 27B and 11B; that was wrong).
  036240B + 27B = 036267B holds 337B; 036260B + 11B = 036271B holds 336B. A third entry at 036242B
  uses A as it comes and keeps it in B-174. Then B-166 is loaded into X and compared with 2
  (036243B-036245B); when the test does not skip, MON 64 (ERMSG, 036247B) prints error number A, and
  when X is not zero after that, word 14B is stored at 1 past (B-116) - 13B.
  The texts, from ndmonlib metadata/sintran_error_texts.txt (measured on lane 2, 2026-11-30):
  337B = NOT OCTAL NUMBER, 336B = ILLEGAL SEGMENT NAME. So an 8 or 9 without D prints NOT OCTAL
  NUMBER (NOT VALIDATED for this command: no boot has typed it yet). Code 23B NOT DECIMAL NUMBER is in
  the same list; where S3CP uses it was not looked for.

## The field reader at 035720B (read from code, NOT VALIDATED)

035720B is called by MBDYN at 040153B. It clears B-166, B-167 (counters), B-144 and B-170 (the count
of digits 8 and 9), keeps A in B-142, and reads characters through pointer words 036000B = 027222B
(CREAD) and 036001B = 036667B. It stops at a carriage return (15B) or a comma (54B) (035754B-035760B).
When B-166 is zero at that point (nothing in the field) it returns through B-36 (035762B-035764B);
otherwise it goes on through 036004B = 027417B and 036005B = 027235B (O1REA). So an empty field
returns early here, before the number reader; this matches "no number = own terminal" being decided
by the caller, but which caller code picks the own terminal is still not read.

## CHTER's pointer words

037603B and 037604B are data words, not code: they hold 017471B and 027417B, the targets of the
calls at 037575B and 037600B. 027417B is the same routine 035720B goes to after a non-empty field
(036004B). Neither 017471B nor 027417B lies inside the 003-S3CP listing, so they were not read here.

## Number reader in ndmonlib today

Checked in ndmonlib (src/support):

- mon_command_line.c `decimal()` (line ~2566): decimal digits only, optional minus, at most 9
  digits, no D or B suffix. Used by `terminal_of_end()`.
- mon_rt_loader.c `number()` (line ~265): octal only, no sign, no suffix, max 177777B; it reports an
  8 or 9 apart (return 2).

Neither reads the S3CP form (minus allowed, D suffix = decimal, B suffix or none = octal, 8 or 9
without D = error). The build should make ONE shared reader for that form and have both places use
it, not a third copy.

## The targets behind the pointer words (read from code, NOT VALIDATED)

The code below 030000B that S3CP calls is S3IMED (base 026000B), per
command-processor/ITEM1-MAIN-COMMAND-LOOP.md and segments-ref/041-S3IMED; 017471B and 017514B are
named in segments-ref/SINTRAN-DATA_commoncode (FIBCK and GBTIN).

- **027417B = LEAV2** (S3IMED symbol list): a routine return that pops the frame (B-116 less 13B),
  next to 3LEAV at 027430B. So CHTER's jump through 037604B (at 037600B) and 035720B's jump through
  036004B are returns, not choices.
- **017471B = FIBCK** (common code): with X zero it returns at once. Otherwise it walks a list through
  `LDA I ,X 14`, stops at an end word of -1, and returns when the word equals D, stepping X by 1.
  So CHTER first looks D up in a list given by X. What the list holds (terminal numbers, files) was
  not read.
- **017514B = GBTIN** (common code, MBDYN's word 040124B): tests word 44B, bits 40 and 50 of word
  X+3, then divides by 27B or 20B. What it returns was not worked out.

The own-terminal choice is still not found in these routines. The next step is lane 2 (boot 690).

## Where ENABLE-TERMINATION-HANDLING writes (for ndmonlib BUGS M256; read from code, NOT VALIDATED)

From 003-S3CP.dis (L07), ENTRM 076450B / DITRM 076452B:

- 076455B keeps A in B-171: 1 for ENABLE, 0 for DISABLE.
- After the terminal number is read (076544B, through MBDYN), two paths build an address in X and a
  value in T (B-175), then call GET1L (015013B, through 076720B), change one bit, and call PUT1L
  (015016B, through 076722B) to write the word back:
  - B-170 not zero (076547B): X = (B-200) * 7 + 136736B + 5 (076646B-076652B, three P-relative
    words: 076715B = 7, 076716B = 136736B, 076717B = 5), T = 25B (076550B).
  - B-170 zero: X = the word at 076714B (145452B), T = word 12B of a datafield found at 076554B.
- 076666B-076673B: with B-171 not zero the bit is set (`BSET ONE 0 DA`), else cleared.
- What GET1L and PUT1L do with T (a page table, a bank, an offset) was not read, so it is not known
  whether the word is in the background program's RT description, in the terminal's datafield, or in
  a table of 7-word records indexed by number. The bit for USER-BREAK and the one for FATAL-ERROR were
  not told apart here.

## Can ndmonlib keep it without a new structure? (read from ndmonlib include/ndmon/mon_session.h)

- The own terminal's setting is `MonSession.bg_term` (bits 0 and 1), which needs a session.
- MonSystem keeps per background program BAKnn, by nn - 1: `background_terminal[]` (which terminal has
  it) and `background_restart[]`, and `background_rt[]` (the RT descriptions whose address is known).
  A terminal gets its BAKnn only when it is first given one (`mon_background_give`, at log-in); a
  terminal nobody has logged in on has none.
- So keeping the setting for terminal 36 means either giving terminal 36 its BAKnn at the ENABLE
  (which changes which BAKnn later log-ins get) or adding a per-terminal field. Both are choices, not
  a fit into an existing record, and the carve above does not say which matches real. Stopped here:
  the item goes to the owner as a question (M256 stays open).
