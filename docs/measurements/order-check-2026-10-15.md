# The statement order check of PLANC-500 G, `08004C5A` (read 2026-10-15)

Read in `nd500/planc-500-g00.asm`, the table from `planc-500-g00.dom`. Nothing was run. This is the
specification for plan item K3: `src/fe/order.c` ports it as one function with a table of unit
cases (`tests/unit/test_order.c`). The caller side (what runs the check, the catchers) is in
`recovery-2026-10-15.md` and `frontend-map-2026-10-15.md`.

The check runs before each module-level or routine-body statement is parsed (call at `08004684`
from the statement list `08004620`; also from `080063D4`, `08006EFA`, `08008701`). Statement
lists INSIDE a construct (IF, CASE, FOR, DO, ON) do not run it.

Notation: S is the parse state `08008E24`; K the symbol kind of the statement's first word (the
caller's `b.14`); E its symbol entry (`b.18`); N the class nibble of E+4 (bits 1CH-1FH); L is
`08008E30`, D is `08008E38`, R is `08008E44`, Q is `08008E34`.

## 1. Table 08009680 (88 words, kinds 00-57)

| Target | Kinds |
|---|---|
| `08004C73` | 2A (MODULE) |
| `08004C9D` | 15, 16 (IMPORT, EXPORT) |
| `08004CB0` | 13, 14 (TYPE, CONSTANT) |
| `08004CF2` | 03 (type names, that is declarations) |
| `08004F5B` | 11 (INISTACK) |
| `08004F7D` | 12 (ROUTINE) |
| `08004DD4` | 2D (ENDROUTINE) |
| `08004E53` | 2C (ENDRECORD) |
| `08004EF9` | 2B (ENDMODULE) |
| `08004F42` | 18, 19, 1A, 1B, 1D, 1E, 21, 22, 23, 24, 25, 29, 57 (closing words, THEN, DO, ENDUSING) |
| `08004E84` | 02, 04, 07, 17, 1C, 1F, 20, 26, 27, 28, 30, 36, 37, 3C, 3E, 3F, 42, 43, 47, 48, 49, 4A, 54, 55, 56 (executable) |
| `08004F97` | all others: 00, 01, 05, 06, 08-10, 2E, 2F, 31-35, 38-3B, 3D, 40, 41, 44-46, 4B-53 |

Kind 04 (a data element or routine name) is NOT a declaration here: it is executable, so at S=1
or S=2 it is refused. An unknown name (kind 01) and the punctuation kinds change nothing.

## 2. Common code

- Entry (`4C5A`-`4C6D`): `b.1C` (allowed) starts 1, `b.20` (module boundary) 0, `b.24` = old S;
  the case is picked by K.
- Refusal (`4F97`, `4F9B`, `4FAF`): when allowed is 0 the old S is put back and MISPLACED STATEMENT
  is printed through `0800500A` with the name of E (a statement that is a number has no name:
  `""`; kind 2F prints END OF STATEMENT; no entry prints no name); if R is non-zero the second text
  "-IN RECORD SPECIFICATION" follows through `080050C9`. `0800500A` raises an error: a refusal
  always unwinds to a catcher.
- Allowed path (`4FB6`-`5009`), S_new being the state after the case:

| Condition | Result |
|---|---|
| S_new < 2, boundary 0 | return |
| S_new < 2, boundary 1, S_old >= 2 | return |
| S_new >= 2, S_old >= 2 | return |
| S_new >= 2, S_old < 2 | head-end work |
| S_new < 2, boundary 1, S_old < 2 | head-end work |

Head-end work (`4FCD`): R non-zero returns; L != 1 calls `08004A4B` (the export/import check of an
inner module, EXPORTED IDENTIFIER IMPORTED IN AN OUTER MODULE); L = 1 and `08008F94` zero calls
`0801D290` and sets `08008F94` (once per outer module; not read).

## 3. The variables

| Variable | Holds | Written |
|---|---|---|
| S `08008E24` | parse state: 0 after the outermost ENDMODULE, **1 at the start** (set at `0800CE06`), 2 module declarations, 3 routine declarations, 4 routine statements | the check; INLINE (`07E84` to 3, `0800802F` to 4); end of a record body (`08008829`) restores the state saved at `08008714` |
| L `08008E30` | module nesting level | init 0; MODULE increments (`080051F2`; above 100 TOO MANY LEVELS OF MODULE NESTING); `08005745` decrements |
| D `08008E38` | routine depth, 1 = outermost | routine start `07248` increments (then calls the check with K=3 at `0728E`); ENDROUTINE work `07B50` decrements |
| R `08008E44` | non-zero inside a record body (the record entry) | record body `08008767`, restored `080087F0` |
| Q `08008E34` | marker of the construct: 1 at MODULE with L=0, after IMPORT, after TYPE; 2 at a routine start when Q was 1 and in ENDROUTINE work; 4 during IMPORT, 5 during EXPORT (an error turns them back to 1, `0800502C`); 3 only inside INLINE expansion (`07E7D`) | see the cell |
| `08008E04` | set to 1 at `04EDC` when K=28 (ON) in the executable case; meaning not settled | |

## 4. The cases (allowed only in the states named; every other state refuses)

| Case | Kinds | Allowed when | S after | Notes |
|---|---|---|---|---|
| `4C73` | MODULE | S=0 or S=1 | 1 | boundary := 1; head-end work |
| `4C9D` | IMPORT, EXPORT | S=1 | stays | |
| `4CB0` | TYPE, CONSTANT | S=1, 2 or 3 | stays | at S=4 the state is set to 3 (`4CE8`) with the flag 0: refused, state back to 4 |
| `4CF2`, N=B | kind 03, class B (a routine heading) | S=1 or 2; or S=3 with R=0; or S=4 with Q=3 | 3 | always sets 3 (`4D5C`); a refusal restores |
| `4CF2`, N=D | kind 03, class D (LABEL) | S=3 | stays | |
| `4CF2`, other N | kind 03, an ordinary declaration | S=1, 2 or 3 | 1 becomes 2; 2 and 3 stay | at S=4 refused (state back to 4); "4 to 3" is dead code |
| `4DD4` | ENDROUTINE | S=3 or 4 | see below | |
| `4E53` | ENDRECORD | (S=2 or 3) and R non-zero | stays | |
| `4E84` | executable | S=3 or 4 | see below | |
| `4EF9` | ENDMODULE | (S=1 or 2) and L>0 | L=1: 0; L>1: 1 | boundary := 1; head-end work if S_old=1 |
| `4F42` | closing words, THEN, DO | S=4 | stays 4 | |
| `4F5B` | INISTACK | S=3 and D=1 | stays 3 | |
| `4F7D` | ROUTINE | always | L>0 and S=1: 2; else stays | never refused |
| `4F97` | all others | always | stays | |

**ENDROUTINE, once allowed:** Q=3: S unchanged. Otherwise S=3: call `080076A9` (the INISTACK check,
`04E0A`) and `080144BE`; S=4: neither. Then `08007118` is copied to `0800B510`; D=1 gives S=2,
D not 1 gives S=3.

**Executable, once allowed:** S=3 and Q not 3: `080076A9` is called BEFORE the statement is read
(`04EB6`): INISTACK INVOCATION MISSING when the main program has not had its INISTACK; the error
returns with S still 3, and the body's catcher drops the whole statement. S=3 (the check passed, or
Q=3): `080144BE` is called, and K=28 sets `08008E04`. Then S := 4 (`04EEF`); at S=4 `080076A9` and
`080144BE` are skipped.

## 5. The probes

| Probe | Explanation |
|---|---|
| INI07 | PROGRAM main (class B at S=2) gives S=3. The IF (4E84, S=3): INISTACK INVOCATION MISSING, the statement is dropped, S stays 3. INISTACK (4F5B, S=3, D=1) allowed, S stays 3. ENDIF (4F42 needs S=4): MISPLACED STATEMENT "ENDIF". Line 8 is executable: allowed, S=4. |
| LEX02 | `PROGRAM : main` never reaches the check (the declaration catcher `080063DC` skipped it); S stays 2. INISTACK refused (4F5B needs S=3); `1 =: a` refused (4E84 needs S=3 or 4), name `""`; ENDROUTINE refused (4DD4 needs 3 or 4); ENDMODULE allowed at S=2 with L=1, S=0. |
| LEX67 | The ENDMODULE is refused (4EF9 needs S=1 or 2), so S is 3 or 4 at line 11; the ENDROUTINE at line 10 gave no message and did not bring S to 2 (probably skipped by the catcher). |
| DCL16 | No MISPLACED message, so no refusal by the check; the messages for the label are the parser's. Statement lists inside the IF do not run the check. |
| DCL24 | Only line 5 is a refusal: `LABEL` at S=2 (class D needs S=3, or an executable kind needs S 3-4); the rest are parser messages. |
| CMD21 | The check starts at S=1 (before MODULE); line 2 reads `ka` as a statement and refuses it (S=1 is not 3-4): MISPLACED STATEMENT "KA". Line 3 MODULE: ILLEGAL SYNTAX is the parser's. |
| MAC19 | After INTEGER (S=2) the number statements are executable and refused (4E84): MISPLACED STATEMENT ""; the statement is parsed as an expression all the same (`0800D33C`), which gives the warning. |

## 6. Not settled

`080076A9` (what exactly it tests besides "the main program has had its INISTACK"), `080144BE`,
`0801D290`, `08004A4B` (called at MODULE start with L=0), the kind of LABEL and of `ka` in CMD21,
what Q = 3 stands for besides INLINE, and `08008E04`.
