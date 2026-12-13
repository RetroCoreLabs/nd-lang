# PLANC-500 G: routine levels and statement lists after a routine refused inside a record (2026-12-13)

Measured under nd500x with an instruction trace of the compile (`TRACEF`, `tools/oracle/planc500-oracle.sh`) of
the stored probes `tests/oracle/dcl/K4P90`, `K4P255`, `K4P256`; each compile gave its stored `.diag` again. Not
checked on a real ND-500. The trace shows registers only, so the words `08008E24` (parse state), `08008E34`
(the order check's level), `08008E38` (routine depth) and `08008E68` (the current routine) were followed through
every instruction that names them by address (a read shows the value in the register it loads, a store shows the
register it stores); a value written from a frame word is filled in from the next read (marked `*` below). The source
position is the text the byte reader had handed out (`080017DC`), which runs about one line ahead of the statement.

## What the routines are

- `080076A9` is **not** the routine end. It is the INISTACK check of the order check, called from the ENDROUTINE
  case `08004E0A` and from the executable-statement case `08004EB6` (as `docs/measurements/order-check-2026-10-15.md`
  says), and in these probes it always returns at `08007862` with no message.
- The routine end is `08007863`. Its only caller is the statement list `08004620`, the ENDROUTINE case:

      080047F2  w test  08008E38
      080047F8  if <= go 08004808        ; depth 0: no routine end
      080047FA  call    08007863         ; the routine end
      08004802  call    08004628         ; (error: the catcher)
      08004808  ret                      ; the list returns, in both cases

  So every ENDROUTINE a list meets makes that list return, and runs the routine end once if `08008E38` > 0. The list
  does not take the word: whoever called the list reads it next.
- The routine end takes `08008E38` one down (`08007B50`) and works on the routine `08008E68` points at; it does not
  change `08008E68`. A routine declaration (`08006EFA`) keeps the old `08008E68` in its frame when it enters the
  routine (`08007212`, `08007219`) and puts it back at `08007561`, only when its body list returns normally.
- A routine heading inside a record inside a routine is entered (`08007219`: `08008E68` = it, `08008E38` one up)
  before the order check `0800728E` refuses it (MISPLACED STATEMENT "<name>", printed with its own name); the error
  leaves the declaration, so nothing is put back.

## The trace

`8E68` values: `08016AF4` is P, `08016C24` is M2, `08016C88` is S. "list" is `08004620`, "rend" `08007863`.

K4P90 (and K4P255, the same up to line 10):

| event | source | 8E24 | 8E34 | 8E38 | 8E68 | |
|---|---|---|---|---|---|---|
| list from `0800755A` (P's body) | line 3 | 3 | 2 | 1 | `08016AF4` | |
| list from `080087CE` (the record) | line 5 | 3 | 2 | 1 | `08016AF4` | |
| PROGRAM : m2 refused, entered | line 7 | 3 | 2 | 2 | `08016C24*` | 7/M2 MISPLACED |
| ROUTINE VOID,VOID : s refused, entered | line 8 | 3 | 2 | 3 | `08016C88*` | 8/S MISPLACED |
| rend from `080047FA` (record's list) | line 9 | 3 | 2 | 3 -> 2 | `08016C88` (read at `080078AD`) | |
| record's list returns `08004808` | line 9 | 3 | 2 | 2 | | EXPECTS "ENDRECOR", ILLEGAL SYNTAX "ENDROUTINE" (`0800C777` twice) |
| rend from `080047FA` (P's list, same word) | line 9 | 3 | 2 | 2 -> 1 | `08016C88` (read at `080078AD`) | |
| P's list returns `08004808`; P's declaration puts back 0 (`08007561`) | line 9 | 3 | 2 | 1 | 0 | |
| module's list reads on (same `08004620`) | line 10 | 2 | 2 | 1 | 0 | MISPLACED "ENDRECORD", no routine name |
| rend from `080047FA` | line 11 | 2 | 2 | 1 -> 0 | 0 (read at `080078AD`) | OUT-VALUE warning (`08007900`), NOT PREVIOUSLY DECLARED "M2" (`08007A64`) |
| module's list returns, `08004616` calls it again | line 11 | 2 | 1 | 0 | 0 | |
| PROGRAM main ... ENDROUTINE | lines 12-15 | | | 1 -> 0 | | normal |

K4P255 differs only after line 10: `q + 1 =: q` (line 11) is read in state 3 -> 4 by the module's list, and the
ENDROUTINE of line 12 is the rend with `08008E68` = 0 (the two warnings on line 12).

K4P256 (only PROGRAM : m2 in the record):

| event | source | 8E24 | 8E34 | 8E38 | 8E68 | |
|---|---|---|---|---|---|---|
| PROGRAM : m2 refused, entered | line 7 | 3 | 2 | 2 | `08016C24*` | 7/M2 MISPLACED |
| record's list returns at ENDRECORD (`080047EF`) | line 8 | | 2 | 2 | | |
| `q + 1 =: q` in P's list | line 9 | 3 -> 4 | 2 | 2 | | |
| rend from `080047FA` (P's list) | line 10 | 3 | 2 | 2 -> 1 | `08016C24` (read at `080078AD`) | no message |
| P's list returns; P's declaration puts back 0 | line 10 | 3 | 2 | 1 | 0 | |
| the module's list reads lines 11-16 in state 3, then 4 | lines 11-16 | 3, 4 | 2 | 1 | 0 | 13 ILLEGAL SYNTAX ":", 14 MISPLACED "PROGRAM", 15 MISPLACED "INISTACK" |
| rend from `080047FA` | line 17 | 2 | 2 | 1 -> 0 | 0 (read at `080078AD`) | OUT-VALUE warning only |

## The rules read from it

1. **Whether a list returns after a routine end:** always. `080047F2`-`08004808` returns from the list after every
   ENDROUTINE; the routine end runs first when `08008E38` > 0. Which routine it ends is not tied to the list: it is
   the one `08008E68` points at.
2. **NOT PREVIOUSLY DECLARED "M2" in K4P90 and not in K4P256:** the walk of the routine end (`080079C8`-`08007A64`)
   names an entry of the current level (bits 10H-12H of +4 = `08008E34`) and depth (bits 13H-16H = `08008E38`) of
   kind 4 whose byte +9 has bit 0 set and bit 3 clear (`08007A3E`-`08007A4C`); bit 0 means "not yet defined"
   (`routine_undeclared_names`). The writes to byte +9 were found in a second trace of K4P256 and K4P90, by every
   `putbi r.8,...` run with R at the entry (the word at +8 holds byte +9 in bits 10H-17H: bit 10H+n is bit n of byte
   +9, seen in the byte the walk loads):
   - `0800BCAC` (`w1 putbi r.8,10H`, W1 = 1) when the heading is declared: bit 0 set (M2 line 7, S line 8, P line 3);
   - `080133DE` (`w2 putbi r.8,13H`, W2 = 1), in `08013202`, called inside the routine end `08007863` through
     `0801C9E4` (K4P256: the routine end entered at trace line 213448, the write at 217947, its return `08007B94` at
     340025): bit 3 set on the entry R points at, which is `08008E68` (K4P256: M2 at line 10; K4P90: S, twice, at
     line 9; never M2, never P).
   The walk then loads byte +9 of M2: 01H in K4P90 (bit 3 clear: named), 09H in K4P256 (bit 3 set: not named). The
   ENDMODULE walk (`080055F8`, `08005609`) loads 01H for P in both probes: no routine end ran with `08008E68` at P,
   so P is named at the ENDMODULE. So the routine end does not clear bit 0; it sets bit 3 of the routine
   `08008E68` points at, and the walks name an entry with bit 0 set and bit 3 clear.
3. **PROGRAM : main among statements** (K4P256 line 14): the list runs no order check for kind 3 (`08004675`); the
   table sends it to the expression reader, which reads it as a declaration (`08009377` -> `0800B79A`); the place of
   the name is chosen by the class of its type (`08008D5B`, table `08009E68`), and class B gives MISPLACED
   STATEMENT "PROGRAM" (`08008E42`, descriptor `08009E5C`). The same in a plain routine body: new probe
   `tests/oracle/dcl/K4P369` (`q + 1 =: q`, then `PROGRAM : m2`): 6/P MISPLACED STATEMENT "PROGRAM", equal on
   PLANC-100 F (`tests/oracle100-fe/K4P369`).

## PLANC-100 F

First round: the F probes were run, not traced: K4P256 and K4P369 give G's messages without the WARNING ILLEGAL
SYNTAX "M2" of line 7 (`tests/oracle100-fe`); K4P90 and K4P255 do not finish on F (no summary line).

### Traced (third round, 2026-12-13)

Run in nd100x `--shell` (the oracle's shell lane, `tools/oracle/shell100.py`: the same root, `RUN-PROGRAM
PLANC-100-F00`, `COMPILE T1:PLNC,"T1:LIST","T1"`), with the instruction trace `-t`; nd100x at e73eebf. Not checked on
a real ND-100. Addresses are octal word addresses of the program: code address a is word a + 100H of
`(SYSTEM)PLANC-100-F00:PROG` (first 512 bytes dropped, words byte-swapped, `nd100-dis`); data words (marked "data")
are in bank 2 on the alternative page table. The call stack was rebuilt from the trace: a routine head calls the
frame stub `167075`, which makes the frame; the stub `167132` leaves it. The place of each message is the trace
line of its first MON 2.

What F prints on K4P90, K4P255, K4P370, K4P371, K4P372: exactly G's messages up to the second ILLEGAL SYNTAX
"ENDROUTINE" of line 9 (and the second OUT-VALUE warning of line 9 on K4P370, K4P372), then a blank line and
` - ASSERT VIOLATION AT 136747B`, and the program ends (MON 0, no summary line). The text is the compiler's own (in
the :PROG file). The SINTRAN lane's stored `.diag` of K4P370 (no summary line) agrees.

The routines (stack at the messages of K4P90):

- `016066` is the statement list (called from the module `016056`, the routine body `030534`, the record `034252`);
  its case jump `016140`-`016142` goes by the statement kind, and kind 55B (ENDROUTINE) lands on `016243`: `LDA` the
  data word `015744`, and when it is above 0 it calls the routine end `031214` (`016246`), else `016250`. This is G's
  `080047F2`-`080047FA`: the data word `015744` is the routine depth (2 at the second routine end of K4P90 line 9,
  3 at the first).
- `024637` the declaration, `027225` the routine declaration, `023463` the TYPE statement, `032772`/`034134` the
  record; `017136` (from `030020`) gives MISPLACED STATEMENT for the routine heading in the record; `052350` (from
  `034260`) EXPECTS "ENDRECOR", and (from `052571`, `023700`) the second ILLEGAL SYNTAX "ENDROUTINE".
- The routine end `031214` runs twice in K4P90 before the stop, both with the current routine (data word `015757`,
  read at `031244`) = `045410`, the entry made while S's heading was read (first seen at trace line 336852, in the
  declaration that began at 334924 and gave 8/S MISPLACED): first from the record's list (depth 3, trace line
  368278), then from P's list at the same word (depth 2, 416177). So F, like G, runs the routine end of the refused
  routine S twice, and does not put the current routine back.
- Each routine end calls `104363` at `031334`; down that chain `137017` -> `137672` -> `101672`. `101672` takes the
  routine entry: `101676` loads its word +14. At the first routine end it is 0 (trace line 369527); `101704`-
  `101706` take the data word `022417` (456B), and `101775` stores it into word +14 (`101777`-`102001` also set
  bit 3 of word +3). At the second routine end word +14 is 456B (417272), so `101715`-`101716` take word 1 of
  address 456B (466B) as an operation code and pass it to `135535` (`101722`). `135535` compares it with 46B,
  50B-53B, and `136366`-`136433` index a byte table with it and, as it is above 77B (`136431` `SKP IF DT MGRE SA`),
  jump to `136747`: `JPL I` to `167232`, which prints ASSERT VIOLATION AT 136747B and leaves.
- K4P373 (only `ROUTINE VOID,INTEGER : m2` in the record), traced the same way: three routine ends, each on a
  different routine - M2 (`045367`, line 10, word +14 was 0), the routine at address 0 (line 13, after P's
  declaration put back 0; word +14 of address 0 read as 0 and 463B stored there), and MAIN (`045242`, line 17). No
  routine end meets a word +14 it set itself, and F prints G's five messages and the summary line.

So the cause: the routine end of a refused routine entered inside a record runs on that routine every time a list
meets an ENDROUTINE while it is current (as on G), and the second time F's code generation reads the list it left
behind the first time as an operation; the operation is out of range and the compiler stops on its own assert.
What the word at the end of that list holds (here 466B, a word of the frame area) decides the stop; it was above
77B on all five probes. A second routine end on the routine at address 0 (after the first one stored 463B there)
was not reached on F: every probe with one stopped earlier.

K4P374 (the routine around inside another routine), shell lane: 8/M2 MISPLACED and the record warning, 16/MAIN
MISPLACED STATEMENT "INISTACK", 19 MISPLACED STATEMENT "ENDMODULE", no summary line; then F waits for more source
(nd100x: MON 1 on the terminal with the input ended) and answers the next command with ILLEGAL MODULE TERMINATION.
Not traced.

## Ours

`src/planc/fe/parse.c`: `orphan_heading` enters the refused heading (only PROGRAM, and ROUTINE VOID,VOID on G, with
the routine around at the outer level of the module), `orphan_end_run` is the routine end of such a routine at an
ENDROUTINE a body list meets, `routine_body_and_end` reads the routine around on when its ENDROUTINE was taken that
way and gives the two warnings at its next ENDROUTINE; the routine is named at the ENDMODULE (`end_lost`). What is
not traced is refused by name.

## The shapes left open, measured (second round)

New probes `tests/oracle/dcl/K4P370`-`K4P377` (the same files in `tests/oracle100-fe`), run on PLANC-500 G
(nd500x) and PLANC-100 F (nd100x shell lane; K4P374 fell back to SINTRAN). Traces of the G compile of K4P370,
K4P376 and K4P377 (`TRACEF`), read against `nd500/planc-500-g00.asm`. Not checked on a real ND-500.

| probe | shape | G | F |
|---|---|---|---|
| K4P370 | K4P90 with `ROUTINE VOID,INTEGER : s` | K4P90's messages and ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN at line 9 twice: before EXPECTS "ENDRECOR" and after the second ILLEGAL SYNTAX "ENDROUTINE" | no summary line |
| K4P371 | the same with `INTEGER,VOID` | exactly K4P90's | no summary line |
| K4P372 | the same with `INTEGER,INTEGER` | as K4P370 | no summary line |
| K4P373 | only `ROUTINE VOID,INTEGER : m2` in the record | 7/M2 MISPLACED, the record warning; 10/M2 the OUT-VALUE warning; 13 the OUT-VALUE warning; 18 NOT PREVIOUSLY DECLARED "P" | the same (no WARNING ILLEGAL SYNTAX: there is no PROGRAM) |
| K4P374 | K4P256 with the routine around inside another routine | no summary line | did not come back |
| K4P375 | K4P256 with the main program around | 7 the PROGRAM warning, MISPLACED, record warning; 9/M2 MISPLACED STATEMENT "INISTACK"; 14 OUT-VALUE warning; 15 NOT PREVIOUSLY DECLARED "MAIN" | the same without the line 7 warning |
| K4P376 | the ENDROUTINE inside an IF in the routine around | 11/M2 MISSING KEYWORD, ENDIF/ENDCASE/ENDFOR/ENDDO OR ENDON; 12 MISPLACED "ENDIF"; 15 OUT-VALUE warning; 20 NOT PREVIOUSLY DECLARED "P" | the same without the line 7 warning |
| K4P377 | K4P256 with `RETURN` as the last statement of the body read on | 13 MISPLACED STATEMENT (no word); no OUT-VALUE warning at 14; 19 NOT PREVIOUSLY DECLARED "P" | the same without the line 7 warning |

What the code and the traces show:

1. **The out-value at a routine end** (`08007863`): `080078A5` tests `08008E88`; when it is 0, `080078AD`-`080078B5`
   compare the word +18 of the type of `08008E68` with VOID (`08011464`); not VOID, and bit 40H of byte +31 of the
   type clear (`080078EA`-`080078F1`): the warning at `08007900`. Then `08007907` clears `08008E88`. In the K4P370
   trace all three routine ends with `08008E68` at S or at 0 reach `08007900`; the main program's does not (VOID).
   So an orphan with an out-value gives the warning at every routine end that acts on it; the in-value plays no part
   (K4P371 = K4P90).
2. **`08008E88` is the "RETURN read" flag.** The statement lists clear it at the start of each statement
   (`0800465C`, `080048B1`, the expression statement `0800D35D`); the expression reader sets it when it takes the
   word RETURN (`0800E782` replaces the RETURN entry by `08008E7C`, `0800E789` sets 1).
3. **RETURN in the body read on** (K4P377): `08008E7C` is 0 there: the routine declaration around set it for its
   own body only (`080074B3`) and put the module's value back (`0800756F`). The trace shows the entry read through 0
   (the trap handler `08003A46` moves R to `08000000`, G's zero data), the next word, ENDROUTINE, read at
   `0800F143` and matched by none of the tests `0800F15B`-`0800F1B0`, and MISPLACED STATEMENT with no word from
   `0800FBE2`/`0800FC06` (`0800500A`). No statement start runs before the ENDROUTINE (it is not taken by the error),
   so the routine end finds `08008E88` = 1 (trace: `080078AB` goes to `08007907`): no warning.
4. **The INISTACK check** `080076A9` gives INISTACK INVOCATION MISSING (`080076E6`) only when `08008E34` = 2,
   `08008E38` = 1 and the type of `08008E68` is the main program's (`08011480`) with `08008E70` = 0. With M2 entered
   inside the main program `08008E38` is 2 (`080076C0`): no message for lines 10 and 11 of K4P375; after the main
   program's declaration put back 0, the type read through 0 is not `08011480` (`080076CF`): no message either.
   The INISTACK of line 9 is refused by the order check, as ours already did.
5. **An ENDROUTINE in a list inside a construct** (K4P376): the trace has three routine ends, all from the
   ENDROUTINE case of `08004620` (`080047FA`); the IF's list (`080048B1`) runs none. The IF's list returns at the
   word, the IF gives MISSING KEYWORD, and the body list of P meets the same ENDROUTINE and runs the routine end of
   M2 (line 11). Ours already read it that way; K4P376 matched before this round.

Ours, built from these (`src/planc/fe/parse.c`): `orphan_heading` takes ROUTINE `<VOID|INTEGER>,<VOID|INTEGER>` on
G and keeps whether the out-value is not VOID; `orphan_end_run` gives the OUT-VALUE warning for such an orphan;
the INISTACK message is not given while an orphan is entered (`stmt_list_plain`, the ENDROUTINE in
`stmt_list_closers`); the main program around is read on as any routine; `parse_return_statement` gives MISPLACED
STATEMENT for a RETURN directly before the ENDROUTINE of a body read on, and the end of that body then gives no
warning (`lost_return`; the message is not counted by the order shadow, `expr_misplaced`). In the MANIFESTs:
G K4P370-K4P373, K4P375-K4P377; F K4P375-K4P377.

Built (third round, from the F trace above): the same ROUTINE headings on F; at the second routine end of the same
refused routine ours stops as F does (`orphan_end_run`, `stop_as_the_real_compiler`): K4P90, K4P255, K4P370-K4P372 on
F give F's messages and then nothing (`tests/oracle100-fe`, compared by hand, limit 4; not in the MANIFEST, which
takes finished probes); K4P373 in the F MANIFEST.

Still refused by name: other heading types, attributes and parameters; a routine around
that is not at the outer level of the module (K4P374: neither compiler finished, nothing to match); RETURN in a body
read on followed by anything but ENDROUTINE, and other last statements than RETURN for which `ends_routine` is not
0; the refusal for an ENDROUTINE in a list that is no body in `stmt_list_closers` (not reached by K4P376).
