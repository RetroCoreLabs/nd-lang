# The front end of PLANC-500 G against src/fe (plan K1, 2026-10-15)

The map for phase K: every routine of the real compiler's front end (`nd500/planc-500-g00.asm`,
addresses in hex), what it does, and the `src/fe` code that stands for it today:

- **READ**: `src/fe` follows the real code as it was read.
- **FITTED**: built from probe output or the manual; no real routine was read behind it.
- **MISSING**: the real compiler has it and `src/fe` has nothing like it.

Read only; nothing was run. The scanner is in `lexer-real-2026-10-15.md`, the error catchers,
parse states and message routines in `recovery-2026-10-15.md`. Part 1 is the statement level,
declarations, symbol table and messages; part 2 the expressions and type checks.

Count over both parts (one main mark per row, counted row by row 2026-12-13: the old line said READ 4,
FITTED 65, MISSING 13, which the rows did not give): READ 3, FITTED 64, BUILT 2, MISSING 8, not read or not
settled 7 (brought up to date 2026-12-12 for the messages built since: each row names the probes,
all in tests/oracle/MANIFEST or tests/oracle100-fe/MANIFEST and equal). 2026-12-14: the rows read or built
on 2026-12-13 (`k4-g-routines-2026-12-13.md`, PLAN.md K4) carry their new marks: `0801D290`, `0801C462`, labels,
`0800E41E`, `0800FBE2`, `0800FB98`, `0800B455`, `0800FEC8` READ or BUILT, `0800AA14` BUILT, `0800A1BA` FITTED with
its message sites read, the DEBUG-MODE command message built. Still MISSING: `0800BC29` (not needed in C) and ","
as an operator (`0800F15D`); not checked: `0800F104` and the operand-start row "all others". The two READ rows of part 1 are `080076A9` and `0800C67E`; seven catcher pieces are
READ inside rows marked FITTED (`08004628`, `08004892`, `080049B5`, `080063DC`, `0800972B`,
`0800E41E` for IF conditions, `0800D344` for refused statements).

## Part 1 - Statements, declarations, symbol table, messages

Settled by this part (they were open in `recovery-2026-10-15.md`): symbol kind 26H is GO; kind
2EH is one of the six error names (ROUTINEERROR, OVERFLOW, ASSERTFALSE, RANGEERROR,
POINTERERROR, STACKERROR), the word ON expects at `0800A0A9`; FOR and DO have two statement
lists, the body and then an EXITFOR or EXITWHILE part.

### 0. Symbol kinds (byte +4 of an entry, bits 0-6)

Kinds that have a predeclared word:

| Kind | Word |
|---|---|
| 02 | constants: TRUE, FALSE (class 6), NIL (class 8) |
| 03 | types; the class is the type class |
| 04 | data element or routine, by class: 2 = `@`, 4 = ERRCODE, B = the 35 operator and routine names with 143 versions |
| 05-0C | POINTER, ARRAY, SET (class C), RANGE, PRECISION, PACK/PACKED, READ, WRITE |
| 0F-16 | RECORD, TYPEOF, INISTACK, ROUTINE, TYPE, CONSTANT, IMPORT, EXPORT |
| 17-1B | IF, THEN, ELSIF, ELSE, ENDIF |
| 1C-1E | CASE, INCASE, ENDCASE |
| 1F-24 | FOR, DO, EXITFOR, EXITWHILE, ENDFOR, ENDDO |
| 25-2D | WHILE, GO, ASSERT, ON, ENDON, MODULE, ENDMODULE, ENDRECORD, ENDROUTINE |
| 2E | the six error names |
| 2F-35 | `;`, `(`, `)`, `?`, `:`, `,`, `.` |
| 38-3A | `:=`, `=:`, `:=:` |
| 3B | `=` (8 versions) |
| 3E-4A | ADDR, IND, FORCE, CONVERT, MININDEX, MAXINDEX, INSERT, REMOVE, APPEND, SIZE, BIT_SIZE, BIT_POSITION, NEW |
| 4F | a module scope |
| 52, 53 | ALIAS, REVERSE |
| 54, 55 | `++`, `--` |
| 56, 57 | USING, ENDUSING |

Kinds that only the symbol reader makes (`0800BF1A`, from its table `0800A284`): 00 end of input
(`0800C142`); 01 unknown name (entry `08011608`, through `080114D4`); 02 number constants
(`0800B69B`, `0800B79A`); 3C string (`0800C02D`); 37 from scanner kind 6, which is not read
(`0800C051`); 4B macro name (`0800BFC5`). Not read: 0D, 0E, 36, 3D, 4C-4E, 50, 51.

RETURN and ERRETURN are kind 04 (predeclared routines), not statement words.

### 1. Statement level

Statement table at `08009344`, entries 00-57 (symbol kind to target):
- 01, 03, 0F, 10, 12 to `0800469A`: an expression statement `0800D33C` in state 4, otherwise a
  declaration `080063D4`.
- 02, 04, 07, 30, 36, 3C, 3E, 3F, 42, 43, 47-4A, 54, 55 to `080046D2`: an expression statement.
- 11 to `08007B95`; 13 to `08005F2E`; 14 to `0800614B`; 15 to `08005B13`; 16 to `08005D6C`.
- 17 to `0800960E`; 1C to `08009752`; 1F to `08009B27`; 20 to `08009C66`; 25 to `08009D1F`.
- 26 to `08009FCA`; 27 to `0800A029`; 28 to `0800A060`; 2A to `08005169`; 2B to `080053FF`.
- 2C return; 2D to `08007863`, then return; 2F go on.
- 37 to `0801C462`; 56 to `08009D5C`; 57 to `08009F28`.
- Every other kind to ILLEGAL SYNTAX (`08004848`): that includes 00 (end of input), POINTER,
  ARRAY, RANGE, the error names, THEN, ELSE, ENDIF, EXITFOR and EXITWHILE.

Inner list table at `080094E4`: the same, except: no order check; 01 to `080049D4`; 2D to
MISSING KEYWORD; all closing words, EXITFOR and EXITWHILE end the list quietly (`080049F2`).

Order check table at `08009680`:

| Target | Kinds |
|---|---|
| `08004C73` | MODULE, state 1 |
| `08004C9D` | IMPORT, EXPORT (state 1) |
| `08004CB0` | TYPE, CONSTANT (states 1-3) |
| `08004CF2` | types (class B: routine heading, state 3) |
| `08004F5B` | INISTACK |
| `08004F7D` | ROUTINE |
| `08004E84` | executable statements, state 4 |
| `08004F42` | closing words (state 4 only) |
| `08004EF9` | ENDMODULE |
| `08004E53` | ENDRECORD |
| `08004DD4` | ENDROUTINE |
| `08004F97` | the rest, no change |

| Real routine | Does | src/fe today | Status |
|---|---|---|---|
| `08004610` | calls `08004620` until it returns an error; caller `08002203` (COMPILE) | `fe_parse`, `parse_module` | FITTED |
| `08004620` | statement list: reads a symbol, runs the order check (not for kind 3), dispatches through `08009344`, then reads past `;` and line ends and puts the next symbol back. Callers `08004610`, `08006EFA` (routine body), `08008701` (record body), `08007D92` (INLINE), `08000A1E` | `parse_statements`, `parse_module_items`, `parse_record_body` | FITTED; its catcher `08004628` is READ (`catcher_skip`, `module_catches`) |
| `0800488A` | inner list; callers IF, CASE, FOR, `08009CFC`, ON | `parse_statements` | FITTED; its catcher `08004892` and `080049B5` are READ (`list_catches`, `missing_end`) |
| `08004C5A` | order check, keeps the parse state `08008E24`; callers `08004620`, `080063D4`, `08006EFA`, `08008701` | spread over `parse_statements` and `parse_module_items` | FITTED, with READ pieces (`08004EB6`, `08004F42`, `08004F5B`, `08004E40`) |
| `08004A4B` | called from the check when the module head ends: walks the module's hash table, matches export-state entries (bits 10H-12H = 4) with the outer scope, `08005819` checks the types; EXPORTED IDENTIFIER IMPORTED IN AN OUTER MODULE | `export_outer_imports` | BUILT (the EXPORT loop `08004B73`-`08004C03`: EXPORTED IDENTIFIER IMPORTED IN AN OUTER MODULE, PLANC088, probes dcl/K4P199, K4P200, K4P202-K4P204; the first loop `08004A5C`-`08004B6C` with `08005819`: CONFLICTING DATA TYPES IN CORRESPONDING IMPORT/EXPORT, PLANC090, `import_meets_outer`, probes dcl/K4P209, K4P210, K4P213, K4P224, K4P225, K4P229, equal on G and F; refused by name: two such messages at one head, a routine, types that differ in more than their kind, an outer entry that is no IMPORT) |
| `0801D290` | once per outer module, from the check (`08004FF3`) and from MODULE; with $DEBUG-MODE ON (`080070E0`, `0801D296`) it writes the Symbolic Debugger records and calls `0800500A` nowhere, so it gives no message (`k4-g-routines-2026-12-13.md`) | - (ours writes no debug information) | READ 2026-12-13; nothing to build |
| `080076A9` | INISTACK INVOCATION MISSING | `parse_statements` | READ |
| `0800C67E` | expect a kind; names the missing word by searching the current scope for an entry of that kind | `error_expects`, `expect_kw` | READ (catcher); the name comes from `planc_keyword_name` instead (FITTED) |
| `0800C618`, `0800C652`, `0800C665`, `0800BF1A` | put back one symbol (stack `08008FA4`); read one; peek; the symbol reader | `next`, `peek1`, `eos_back` | FITTED |

### 2. Statements

| Real routine | Does | src/fe today | Status |
|---|---|---|---|
| IF `0800960E` | condition `0800D54B`, expects THEN (18), list, ELSIF (19) or ELSE (1A), expects ENDIF (1B) | `parse_statement` IF | FITTED; ENDIF `0800972B` READ |
| CASE `08009752` | selector `0800E416`, INCASE (1D) parts, ELSE (1A), ENDCASE (1E); INCASE CONTAINS INVALID VALUE, REQUIRE ELSE OR ALL POSSIBLE VALUES..., SET MEMBER OVERLAP (`0800CFB4`) | `parse_statement` CASE, `check_incase` | FITTED |
| FOR `08009B27` | control part `0800D69F` (ILLEGAL CONTROL IDENTIFIER, FOR-ENDFOR LOOP WITH MAXIMUM 1 ITERATION, expects DO, body through `08009CFC`); then an EXITFOR (21) or EXITWHILE (22) part as a second list; "... ALREADY PRESENT WITHIN THE LOOP"; expects ENDFOR (23) | `parse_statement` FOR, `check_for` | FITTED; the EXITFOR/EXITWHILE messages BUILT (PLANC082, PLANC083; probes K4P154-K4P160) |
| DO `08009C66` | body `08009CFC`, optional EXITWHILE part, expects ENDDO (24) | `parse_statement` DO | FITTED |
| WHILE `08009D1F` | WHILE NOT INSIDE LOOP, else condition `0800D54B` | `parse_statement` | FITTED; message built (probes dcl/K4P104, K4P105, pre/CSX27; F K4P104, K4P105) |
| GO `08009FCA` | expects kind 4 (a label); ILLEGAL DATA TYPE if it is not one | `parse_statement` GO | FITTED |
| ASSERT `0800A029` | condition `0800D54B` | `parse_statement` | FITTED |
| ON `0800A060` | expects an error name (2E), list, ENDON (29) | `parse_statement` ON | FITTED |
| INISTACK `08007B95` | `(`, kind 4, `)`; INVALID ARRAY FOR INISTACK INVOCATION | `check_inistack` (ours makes INISTACK a routine) | FITTED |
| USING `08009D5C`, ENDUSING `08009F28` | MUST BE A RECORD OR RECORD POINTER, RECORD-TYPE ALREADY PRESENT AT CURRENT LEVEL; ILLEGAL USING-ENDUSING NESTING | `parse_using`, `parse_statement` | FITTED |
| `0801C462` | kind 37 statement: the inline assembler of `$*` lines (`k4-g-routines-2026-12-13.md`) | - (row D4 of PLAN.md) | READ 2026-12-13; the work is row D4 |
| RETURN, ERRETURN | kind 4 routines, so expression statements | keywords in `parse_statement` | FITTED, a different mechanism |
| labels | the expression statement `0800D33C` places a label (kind 4, class D) whatever follows: ":" expected (`0800D385`), IDENTIFIER ALREADY SPECIFIED/DECLARED (`0800D39B`), GENLDEF (`0801A0F9`) | `parse_label_statement`, `label_placed` | READ and BUILT 2026-12-13 (PLAN.md K4; dcl/K4P231-K4P243, K4P245-K4P250, equal on G and F, in both MANIFESTs; K4P244 finishes on neither) |

### 3. Declarations, routines, modules

| Real routine | Does | src/fe today | Status |
|---|---|---|---|
| `080063D4` (catcher `080063DC`) | type `08008130`, expects `:`; a class-B type goes to `08006EFA`; then names, start values (`08008C70`, `08008F46`), ARRAY BOUNDS MISSING, INITIAL VALUE ILLEGAL HERE, WRITE DECLARATION ILLEGAL IN READ ONLY RECORD, ILLEGAL PREDECLARATION. Callers `08004620`, IMPORT | `parse_decl_statement`, `parse_declaration` | FITTED; catcher READ; INITIAL VALUE ILLEGAL HERE in a record READ and BUILT 2026-12-13 (`08006B28`, `08006202` with the record flag `08008E44`, `08006B8E`, then the catcher; dcl/K4P381, K4P422-K4P424) |
| `08008130` | type parser (TYPEOF, POINTER, RECORD, ROUTINE, ARRAY, SET, RANGE, PRECISION, PACKED, READ, WRITE); INVALID USE OF KEYWORD. Enumerations and ranges in it are not read | `parse_type`, `starts_type`, `forward_type` | FITTED |
| `08008701` | record body: order check plus statement list up to ENDRECORD | `parse_record_body` | FITTED |
| `08008897` | a routine type's parameter list; INVALID TYPE FOR IN-VALUE/OUT-VALUE/PARAMETER/INLINE | `parse_routine_type` | FITTED; message built (probe exp/QF24) |
| `08008F46`, `08008D5B`, `08008C70` | start-value lists (recursive): INCONSISTENT DIMENSIONS, INITIALIZATION VALUES OVERFLOW DECLARED SIZE, INCOMPATIBLE DATA TYPES | `parse_init`, `check_record_init` | FITTED; messages built (INCONSISTENT DIMENSIONS dcl/QL02; OVERFLOW dcl/QD44, QF38-QF41; INCOMPATIBLE DATA TYPES dcl/FB18, FB30, FB31, FIC10, F FIB18, FIB22, FIB30, FIB31) |
| `08006EFA` | routine: heading, `0800760E` PREDECLARATION/DECLARATION CONFLICT, body through `08004620` | `parse_routine` | FITTED |
| `08007863` | ENDROUTINE: TEMPORARY STACK SPACE REQUIRED, ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN; takes the locals out of the table (`0800BD40`, `0800BC29`) | `parse_routine`, `ends_routine` | FITTED |
| `08006263` | declared-name and export check | `declare_how` | FITTED |
| `08009570` | NO MORE SPACE FOR LOCAL DATA-ELEMENTS | `local_space_check` | FITTED (the module-level case read, plan K4; probes dcl/K4P109-K4P111) |
| TYPE `08005F2E` | expects `=` (3B), type; DESCRIPTOR PREVIOUSLY DECLARED TO BE POINTER TYPE | `parse_typedef` | FITTED |
| CONSTANT `0800614B` (also from `08002203`) | name (kind 1), `=`, value `0800D60D` | `parse_constant` | FITTED |
| MODULE `08005169` | the name must be kind 1 (else `0800514A`); a new kind-4F scope entry becomes `08008E0C`; level `08008E30` + 1, above 100 TOO MANY LEVELS OF MODULE NESTING | `parse_module`, `push_scope` | FITTED |
| ENDMODULE `080053FF` | resolves exports and imports (5 messages), restores the outer scope | `parse_module`, `exports_not_declared`, `late_undeclared_names`, `module_end_imports`; `export_named_here` for `08006263` | FITTED; all five messages built: DATA TYPE NOT PREVIOUSLY SPECIFIED (FWD01), IDENTIFIER IN EXPORT, BUT NO DECLARATION (EXQ01-EXQ05, K4P188), NOT PREVIOUSLY DECLARED (DCL66, QD41), ILLEGAL TO EXPORT THIS IDENTIFIER (PLANC086; K4P181-K4P183, K4P191, K4P202, K4P205, K4P207, K4P208; also from `08006263` at the declaration: an INLINE routine, and ILLEGAL SYNTAX for an exported name inside IMPORT), ILLEGAL TO IMPORT THIS IDENTIFIER (PLANC087; K4P185-K4P187, K4P189, K4P190); given in G's order. Not built: a misplaced IMPORT read on after its MISPLACED STATEMENT (K4P206, measured, not in the MANIFESTs), G's hash order for several names |
| IMPORT `08005B13`, EXPORT `08005D6C` | `(` list `)`; IMPORT calls `080063D4` | `parse_import`, `parse_export` | FITTED; read on after MISPLACED STATEMENT in parse state 1 or 2 (`misplaced_import_export`; dcl/K4P206, K4P211, K4P212, K4P214, K4P230, IMP08, MS13, exp/QF22); EXPORT of a data-element or routine of this module is ILLEGAL SYNTAX `0800997C` (`08005DD1`-`08005DEA`; bit 40H of byte +8 not read) |
| `08007D92` | INLINE expansion (ILLEGAL INLINE INVOCATION), from `0801201A` | `inline_expand`, `parse_routine` | FITTED 2026-12-13 (K4P358-K4P366 equal on G and F but the last message of K4P366, PLAN.md row K6). Read 2026-12-13: the message is given when `080073C4` = 1 (`08007DB2`); `080073C4` is the kind of the input source on top of the source stack (`08001BE4` pops, `08001D88`-`08001DBC` pushes; entries of 18H bytes at `08007240`). Source kind 1 is pushed by the INLINE expansion itself (`08007E8B`-`08007E8F`, the argument of `08001CBC`), so the message is for an INLINE routine invoked while the body of another INLINE routine is read for its expansion (the terminal guess was wrong). Measured: dcl/K4P222 (INLINE r2 calls INLINE r1, r3 calls r2): `10/R2 ILLEGAL INLINE INVOCATION`, then ASSERT VIOLATION AT 01000016001 and no summary line; F the same message and no summary. |

### 4. $ commands, macros

| Real routine | Does | src/fe today | Status |
|---|---|---|---|
| `08002203` | command routine: reads the word through `08002094`; help text at `08007ED8` and `08008170`; INVALID/AMBIGUOUS COMMAND, ILLEGAL MODULE TERMINATION, COMMAND NOT PERMITTED WITHIN MODULES, ILLEGAL COMMAND IN MODULE-LIBRARY-MODE / DEBUG-MODE. Calls `08004610`, `0800614B`, `080060F0` (KILL), `0800C1D1`. The table of command words was not read | `command`, `option_command`, `conditional` (`directives.inc`) | FITTED; ILLEGAL MODULE TERMINATION (pre/CMD35, EOF03, EOF04) and COMMAND NOT PERMITTED WITHIN MODULES (pre/QG16, real/RD58, RD60) built; ILLEGAL COMMAND IN DEBUG-MODE built 2026-12-13 (PLANC091, G `08002F2E`, dcl/K4P285, G only: F gives no message); ILLEGAL COMMAND IN MODULE-LIBRARY-MODE read (`08002BE0`, dcl/K4P280, G only) and not built: ours refuses `$MODULE-LIBRARY-MODE ON` by name (`k4-g-routines-2026-12-13.md`) |
| `0800C1D1` | macro definition; ILLEGAL FORMAL PARAMETER IN MACRO, ILLEGAL PARAMETER REFERENCE IN MACRO BODY | `define_macro` | FITTED |
| `0800C42C`, `0800C585` | macro call (kind 4B), from the symbol reader and the character reader | `expand_macro`, `read_actuals` | FITTED |

### 5. Symbol table

| Real routine | Does | src/fe today | Status |
|---|---|---|---|
| `0800BD99` | lookup in ONE scope (`08008E0C`, passed in): hash `((c0 << 3) xor c2) & 7F`, chains at scope+24H, 10-byte compare; skips entries with field 10H-12H = 2 while `08008E34` = 3 | `lookup`, `find_in` (walks a scope chain) | FITTED |
| `0800BCD3`, `0800BD40` | insert, remove: a named entry (+9 bit 0) goes on its hash chain, an unnamed one on slot 80H; through `08021103`, `08021122` | `new_sym`, `declare` | FITTED |
| `0800BC70` | name an entry (+0AH) and insert it; marks module level 0 (bit 1AH) | `declare_how` | FITTED |
| `0800BC29` | free an entry to one of two free lists (`08008F2C`, `08008F30`) | - | MISSING (not needed in C) |
| `0800CE1B`-`0800CE79` | startup: clears the 128 chains, inserts every entry from the start in `080114B4` (08013730) to the end in `080114C0` (0801655C) | `predeclare` | FITTED |

The predeclared entries: 249 are inserted; 248 have a name; one is the outermost scope entry
(kind 4F) at `08016552`, which `080114D0` points to. Entry layout: +0 chain, +4 kind word, +8
flags, +0AH name (10 bytes), +14H next. Kind word: bits 0-6 kind; bits 7-15 entry size in bytes;
bits 10H-12H import/export state (values 2, 4, 5 seen, meaning not settled); bits 17H-1BH level;
bits 1CH-1FH class. Ours predeclares 33 routines with one version each; every keyword is a lexer
table entry instead of a symbol, and INISTACK, ADDR, NEW and the like are routines.

Scopes: a new module scope (`08005169`) copies or links the outer table, loop at `0800524D`, not
read in detail. Routine locals sit in the same table with a level and are taken out at
ENDROUTINE.

### 6. Messages

How they are printed: a descriptor is 12 bytes (text address, 0, length - 1), copied into the
callee's argument area. `080035A8` prints and raises (scanner, commands). `0800500A` prints with
the symbol's text (kind 2F prints "END OF STATEMENT", descriptor `080097FC`) and raises code 0.
`080050C9` is the same and raises nothing. `080035D7` writes "*** ERROR -" or "*** WARNING -";
which of the two a given `080050C9` message gets is not settled. Ours: `diag_at`, `error_text`
and `error_expects` collect the messages and `order_diagnostics` (`support.c`) sorts them
afterwards - FITTED: the real compiler prints each one at once.

Every descriptor of part 1, by routine (error = raises; warn = `080050C9`):
- `08004620`: ILLEGAL SYNTAX `08009338`.
- `0800488A`: MISSING KEYWORD, ENDIF/ENDCASE/ENDFOR/ENDDO OR ENDON `080094D8`.
- `08004A4B`: EXPORTED IDENTIFIER IMPORTED IN AN OUTER MODULE `08009674` (warn).
- `08004C5A`: MISPLACED STATEMENT `080097E0`.
- `0800514A`: IDENTIFIER ALREADY SPECIFIED/DECLARED `0800984C`.
- `08005169`: TOO MANY LEVELS OF MODULE NESTING `08009888`.
- `080053FF` (all warn): DATA TYPE NOT PREVIOUSLY SPECIFIED `08009894`, ILLEGAL TO EXPORT THIS
  IDENTIFIER `080098A0`, IDENTIFIER IN EXPORT, BUT NO DECLARATION `080098D4`, NOT PREVIOUSLY
  DECLARED `080098E0`, ILLEGAL TO IMPORT THIS IDENTIFIER `08009910`.
- `08005819`: CONFLICTING DATA TYPES IN CORRESPONDING IMPORT/EXPORT `0800991C`.
- `08005B13`: NOT PREVIOUSLY DECLARED `08009954`, `08009960`.
- `08005D6C`: ILLEGAL SYNTAX `0800997C`.
- `08005F2E`: ILLEGAL SYNTAX `08009994` (warn), DESCRIPTOR PREVIOUSLY DECLARED TO BE POINTER TYPE
  `080099D4`.
- `080060F0`: UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME `080099E0`.
- `08006263`: ILLEGAL SYNTAX `08009A04`, ILLEGAL TO EXPORT THIS IDENTIFIER `08009A10`.
- `080063D4`: ILLEGAL DATA TYPE `08009A1C`, `08009A70`; PREDECLARATION/DECLARATION CONFLICT
  `08009A58`; IDENTIFIER ALREADY SPECIFIED/DECLARED `08009A64`, `08009B74`; ARRAY BOUNDS CONFLICT
  WITH A PREDECLARATION `08009AA8`; ARRAY BOUNDS MISSING `08009AC8`; ILLEGAL SYNTAX `08009AD4`,
  `08009AF8`; NOT IMPLEMENTED `08009AEC`; INITIAL VALUE ILLEGAL HERE `08009B20`; WRITE DECLARATION
  ILLEGAL IN READ ONLY RECORD `08009B5C`; ILLEGAL PREDECLARATION `08009B68`.
- `08006EFA`: ILLEGAL PREDECLARATION `08009B8C`, `08009BE4`; CONFLICTING DATA TYPES... `08009B98`;
  ILLEGAL SYNTAX `08009BB0`; MISPLACED STATEMENT `08009BCC`.
- `0800760E`: PREDECLARATION/DECLARATION CONFLICT `08009C14`, `08009C20`.
- `080076A9`: INISTACK INVOCATION MISSING `08009C48`.
- `08007863`: TEMPORARY STACK SPACE REQUIRED `08009C54`; ROUTINE WITH AN OUT-VALUE REQUIRES A
  RETURN `08009C8C`; DATA TYPE NOT PREVIOUSLY SPECIFIED `08009CA0`; NOT PREVIOUSLY DECLARED
  `08009CAC`; MISPLACED STATEMENT `08009CB8`.
- `08007B95`: ILLEGAL SYNTAX `08009CC4`; INVALID ARRAY FOR INISTACK INVOCATION `08009CF8`.
- `08007D92`: ILLEGAL INLINE INVOCATION `08009D20`; INVALID PARAMETER LIST `08009D34`, `08009D4C`.
- `08008130`: NOT PREVIOUSLY DECLARED `08009D6C`; ILLEGAL SYNTAX `08009D78`; INVALID USE OF
  KEYWORD `08009DA8`.
- `08008897`: INVALID TYPE FOR IN-VALUE/OUT-VALUE/PARAMETER/INLINE `08009E38`, `08009E44`.
- `08008D5B`: NOT PREVIOUSLY DECLARED `08009E50`; MISPLACED STATEMENT `08009E5C`.
- `08008F46`: INCONSISTENT DIMENSIONS `08009EA4`, `08009EB0`; INITIALIZATION VALUES OVERFLOW
  DECLARED SIZE `08009EE8`; INCOMPATIBLE DATA TYPES `08009F0C`.
- `08009570`: NO MORE SPACE FOR LOCAL DATA-ELEMENTS `08009F40`.
- `08009752`: INCASE CONTAINS INVALID VALUE `08009F6C`; REQUIRE ELSE OR ALL POSSIBLE VALUES USED
  IN INCASE PARTS `08009FB0`.
- `08009B27`: EXITFOR ALREADY PRESENT WITHIN THE LOOP `08009FE4`; EXITWHILE ALREADY PRESENT
  WITHIN THE LOOP `0800A01C`.
- `08009D1F`: WHILE NOT INSIDE LOOP `0800A040`.
- `08009D5C`: MUST BE A RECORD OR RECORD POINTER `0800A070`; RECORD-TYPE ALREADY PRESENT AT
  CURRENT LEVEL `0800A0A8`.
- `08009F28`: ILLEGAL USING-ENDUSING NESTING `0800A0D4`.
- `08009FCA`: ILLEGAL DATA TYPE `0800A0E0`.
- `0800C1D1`: ILLEGAL FORMAL PARAMETER IN MACRO `0800A2CC`, `0800A2D8`; ILLEGAL PARAMETER
  REFERENCE IN MACRO BODY `0800A310`.
- `0800C42C`, `0800C585`: INVALID PARAMETER LIST `0800A31C`, `0800A328`.
- `08002203` (all through `080035A8`): INVALID COMMAND, AMBIGUOUS COMMAND, ILLEGAL MODULE
  TERMINATION `080082DC`, INVALID PARAMETER, ILLEGAL COMMAND IN MODULE-LIBRARY-MODE, ILLEGAL
  CONSTRUCTION OF IF-ENDIF COMMAND, ILLEGAL COMMAND IN DEBUG-MODE, COMMAND NOT PERMITTED WITHIN
  MODULES, ILLEGAL NESTED MACRO DEFINITION, MISPLACED ENDMACRO COMMAND.
- `08001CBC`: TOO MANY NESTED INCLUDES, MACRO/INLINE EXPANSIONS `08007C10`.

Real messages in part 1's area that `src/fe` never gives (by grep, 22): EXPORTED IDENTIFIER
IMPORTED IN AN OUTER MODULE; TOO MANY LEVELS OF MODULE NESTING; ILLEGAL TO EXPORT THIS
IDENTIFIER; ILLEGAL TO IMPORT THIS IDENTIFIER; IDENTIFIER IN EXPORT, BUT NO DECLARATION;
CONFLICTING DATA TYPES IN CORRESPONDING IMPORT/EXPORT; DESCRIPTOR PREVIOUSLY DECLARED TO BE
POINTER TYPE; PREDECLARATION/DECLARATION CONFLICT; ILLEGAL PREDECLARATION; ARRAY BOUNDS CONFLICT
WITH A PREDECLARATION; WRITE DECLARATION ILLEGAL IN READ ONLY RECORD; TEMPORARY STACK SPACE
REQUIRED; ILLEGAL INLINE INVOCATION; INVALID TYPE FOR IN-VALUE/OUT-VALUE/PARAMETER/INLINE;
INCONSISTENT DIMENSIONS; INITIALIZATION VALUES OVERFLOW DECLARED SIZE; INCOMPATIBLE DATA TYPES;
NO MORE SPACE FOR LOCAL DATA-ELEMENTS; WHILE NOT INSIDE LOOP; RECORD-TYPE ALREADY PRESENT AT
CURRENT LEVEL; ILLEGAL CONTROL IDENTIFIER; FOR-ENDFOR LOOP WITH MAXIMUM 1 ITERATION. Taken out
2026-12-13, now given: EXITFOR ALREADY PRESENT WITHIN THE LOOP and EXITWHILE ALREADY PRESENT
WITHIN THE LOOP (PLANC082, PLANC083; probes dcl/K4P154-K4P160, equal on G and F).

Not covered by part 1: inside the type parser `08008130` (enumerations, ranges, sets, pointers
in detail); the table of command words in `08002203`; how a module scope copies the outer one
(`0800524D`); the meaning of entry bits 10H-12H; which `080050C9` messages print as WARNING;
scanner kinds 6 and 8; the routine around `08000A1E`.

## Part 2 - Expressions and type checks

### Structure

- ONE parser routine: `0800E416` (`ents $A0`), running to `0800FC17`. After each call an error
  goes to the catcher `0800E41E`.
- Called from itself (recursion), the IF condition `0800D56D`, CASE `080097C9`, `08009D72`, the
  expression statement `0800D3F4`, `0800D2A7`, `0800D2C2`, `0800D629`, `0800D6E1`, `0800D80D`,
  and the `$` compile-time expression in the symbol reader (`0800C097`).
- What the symbol reader (`0800BF1A`, table `0800A284`) hands it:

| Token | Symbol kind |
|---|---|
| integer number | 02 (`0800B69B`) |
| real number | 02 (`0800B79A`) |
| string | 3C |
| scanner kind 6 (not identified) | 37 |
| `(` `)` `,` end of statement | 30, 31, 34, 2F |
| `@` | 04 |
| unknown name | 1 |
| found name | the entry's +4 bits 0-6 |

- Symbol entries are 30H bytes. +14H and +18H are the operand types of a version, +28H links to
  the next version of the same operator, and for a type entry +24H is its size (INTEGER 4,
  REAL8 8, INTEGER2 2).
- A message descriptor is address, 0, last index (length minus 1).

### 1. Driver and loop

| Real routine | Does | src/fe today | Status |
|---|---|---|---|
| `0800E416` / `0800E45A` | read a symbol, jump on its kind through `0800A55C` | `parse_expr`, `parse_operand` | FITTED |
| `0800E41E` | catcher: skip to kind 18H-2FH, put it back, clear `08008F44`, call `08014227`, pass the error on (`k4-g-routines-2026-12-13.md`) | `expression_catcher_skip`, `stops_catcher` | READ 2026-12-13, as built; what `0800B6B8` holds not read |
| `0800F143` | operator loop: read a symbol; `(`, kind 4 class B, kinds 33, 34, 35, 39, 3A, 3B, 3F, 40, 41, 44-46 go on, anything else ends | `parse_expr` loop | FITTED |
| `0800F1B3`-`0800F1BC` | goes on only if the entry's priority is above the current minimum (strict, so left to right). Priority 2-4 also needs `08008F9C` set (meaning not settled) | `binary_strength`, `y->prio < min` | FITTED |
| `0800F15D` | `,` ends the expression inside a list (`B.18`); otherwise `,` is a binary operator, priority 6, op code 2E | `parse_list` (`,` is never an operator) | MISSING |
| `0800F1D8`-`0800F1F6` | left operand of class 2 (VOID): ILLEGAL DATA TYPE "<operator>" | `check_binary`, C_VOID | FITTED |
| `0800FBE2` | puts the symbol back; a result with no type: MISPLACED STATEMENT "" (`0800FBFB`), to the catcher `0800E41E` (`k4-g-routines-2026-12-13.md`) | the MISPLACED STATEMENT "" of `parse.c` (for example dcl/DCL35, K4P14, K4P93-K4P95, K4P100, K4P114, all equal) | READ 2026-12-13; which stored probe reaches it through this site was not traced |
| `0800FB98` | kind 0 or 1 after an operand: NOT PREVIOUSLY DECLARED (`0800FBA2`), to the catcher `0800E41E`; inside `$` (`08008E2C`) it takes FALSE (`0801147C`) and goes on (`k4-g-routines-2026-12-13.md`) | `parse_expr` stops at an identifier that is not a routine; NOT PREVIOUSLY DECLARED on the stored probes | READ 2026-12-13; the FALSE inside a `$` command not measured |
| `0800F104` | no operand start: ILLEGAL SYNTAX "<symbol>" (`0800F10E`); inside `$`: FALSE | `parse_operand` | not checked |

### 2. Operand-start table `0800A55C` (kinds 00-57)

| Kind | Routine | Does | src/fe today | Status |
|---|---|---|---|---|
| 02 constant, 03 type, 04 value or operator word, 07 SET, 10 TYPEOF, 36 (not identified), 3C string, 3F IND | `0800E63B` | general operand: IND to `08011170`; record or qualifier `0801097A`; versions `0800A1BA`; MONITOR_CALL `0800FC5B` | `parse_operand`, `parse_prefix_call` | FITTED |
| 30 `(` | `0800E475` | E416 again, expect `)` (`0800C67E`) | `parse_operand` | FITTED |
| 54 `++`, 55 `--` | `0800E4A4` | INVALID PARAMETER LIST (`0800E4BF`), ILLEGAL SYNTAX (`0800E511`), ILLEGAL DATA TYPE unless class 4, 5 or 8 (`0800E56B`, `0800E5AD`) | strength 10 only | FITTED |
| 3E ADDR | `0800E8EB` | ILLEGAL SYNTAX (`0800E92C`) | `parse_prefix_call`, `is_addr` | FITTED |
| 42, 43 MININDEX, MAXINDEX | `0800E9F0` | UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME (`0800EA9C`), INCONSISTENT DIMENSIONS (`0800EAD0`) | `parse_prefix_call`, `index_bound_check` | FITTED; both messages BUILT 2026-12-13: a dimension that is no constant UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME "<name>" (PLANC085; the variable's name, or the operator of a sum or difference: probes dcl/K4P169, K4P175, K4P177, K4P179, K4P180), a constant below 1 or above the dimension count INCONSISTENT DIMENSIONS "" (PLANC080; K4P167, K4P168, K4P171-K4P174, K4P178); equal on G and F. A named constant as the dimension, other non-constant forms and an array parameter as the array not measured (refused by name, or left as before) |
| 49 BIT_POSITION | `0800EB0E` | INVALID PARAMETER LIST (`0800EB29`) | `predeclare` | FITTED |
| 47 SIZE, 48 BIT_SIZE | `0800EC68` | INVALID PARAMETER LIST (`0800EC4C`, `0800EE13`) | `predeclare`, `check_std` | FITTED |
| 4A NEW | `0800EF74` | ILLEGAL DATA TYPE (`0800F0E3`) | `predeclare` | FITTED |
| all others | `0800F104` | ILLEGAL SYNTAX | see section 1 | not checked |

Where NOT PREVIOUSLY DECLARED for an unknown name AS AN OPERAND comes from is not settled:
kind 1 goes to `0800F104`, and `08008130` (called at `0800E716`) has that message at
`0800823A`.

### 3. After-operand table `0800A758`

| Kind | Routine | Does | src/fe today | Status |
|---|---|---|---|---|
| 30 `(` | `0800F20C` | node kind 8, E416 for the list; op 2F (`:`) to `080105EF` (INCONSISTENT DIMENSIONS `0801071D`), else `08010075` | `parse_postfix`, `postfix_index`, `part_of_no_array` | FITTED; INCONSISTENT DIMENSIONS of a part BUILT 2026-12-13: the set count against word +28 of the type (`08010714`), an INTEGER, BYTE or two-dimension operand (dcl/K4P403, K4P408-K4P410, K4P413; `docs/measurements/k4-unprobed-sites-2026-12-13.md`) |
| index | `08010075` | MORE SUBSCRIPTS THAN IN THE ARRAY DECLARATION (`08010327`); ARRAY INDEX OUT OF RANGE (`0801055E`, `080105A5`) | `parse_postfix`, `index_range_warning` | FITTED; ARRAY INDEX OUT OF RANGE built for `0801055E` (PLANC089: $OPTION ARRAY-INDEX-CHECK ON, bit 5 of `0800710C`, and every index a constant and one outside its dimension, any number of dimensions, also fewer indexes than dimensions; the dimension tests are joined at `0801023D`-`08010257`, so no message when one index is no constant; probes dcl/K4P192-K4P194, K4P196-K4P198, K4P215-K4P219, K4P227, K4P228); which index lists reach `080105A5` instead of `0801055E` is not read (same text) |
| index | `08011249` | MULTIDIMENSIONAL ARRAY NOT ALLOWED HERE (`080113F1`) | `parse.c` (PLANC084) | BUILT (probes K4P161-K4P166) |
| 04, 33, 34, 3B, 3F | `0800F2B5` | binary operator or routine; RETURN / ERRETURN (`08011470`, `080114E8`): ILLEGAL SYNTAX as a warning (`0800F30A`); calls `0800A1BA` | `infix_routine`, `parse_expr` | FITTED |
| 39 `=:`, 3A `:=:` | `0800F451` | store and exchange: ILLEGAL OPERAND FOR STORE OPERATOR (`0800F502`), ILLEGAL SYNTAX (`0800F621`), ILLEGAL DATA TYPE (`0800F81D`, `0800F86D`); an operator word as target: `0800F52A` + `0800FE10` | `parse_expr` store branch, `check_store` | FITTED; the operator-word target is READ (STO05, 2026-10-15) |
| `0800FE10` | helper: the operand read above the operator's priority (`0800E416` with a higher minimum) | same | READ |
| 35 `.` | `0800F8C4` to `0800B32E` | IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD (`0800B36B`); ... NOT A RECORD COMPONENT (`0800B341`, `0800B442`) | `parse_postfix` | FITTED; component message built (F probe FDKQ02; no G probe) |
| (qualifier) | `0801097A` | QUALIFIER REQUIRED FOR THIS RECORD COMPONENT (`08010A86`) | `parse.c` (about line 2125) | FITTED |
| 40 FORCE | `0800F96A` | warning ILLEGAL DATA-ELEMENT TO BE CONVERTED (`0800F989`) | `check_force` | FITTED |
| 41 CONVERT | `0800F9C8` | the same warning (`0800FA3F`) | `lower.c` (about line 3225) | FITTED |
| 44-46 INSERT, REMOVE, APPEND | `0800FAD3` | ILLEGAL DATA TYPE (`0800FB6E`) | `parse_expr`, `p->ranges` | FITTED |

`:` is kind 33 and a binary operator of priority 7 (`0800F18A`): `parse_expr` takes it that way
since 2026-10-15 (LEX40) - READ for that one case.

### 4. Versions, type rules, calls, constants

| Real routine | Does | src/fe today | Status |
|---|---|---|---|
| `0800A1BA` (from E416 twice, `0801076E`) | operator version selection: walks the versions (+28H), for each the parameters (+1CH), scores the match (`B.24`: 0 none, 2 fit), keeps the best with tie-breaks on conversion counts (`0800A6EF`-`0800A711`). No fit: ILLEGAL DATA TYPE "<operator>" if the entry's +9 bit 0 is set (`0800A731`), otherwise ILLEGAL DATA TYPE with NO name (`0800A74A`); codes 17H, 2EH, 2FH to `0800AA14` | `check_binary`, `check_unary`, `check_std`, `check_user_call` (class rules) | FITTED; the six message sites read and traced 2026-12-13 over 252 stored probes (`k4-g-routines-2026-12-13.md`); the scoring loop itself not followed |
| `0800AA14`, `0800ACB0` | operand against parameter: ILLEGAL DATA TYPE (`0800AAE0` IN, `0800AB59` ",", `0800ABF3` ":") | `range_types_refused`, `in_list_base`, the IN branch of `check_std` (`types.inc`) | BUILT 2026-12-13 for integer and enumeration members (dcl/K4P286-K4P323, in both MANIFESTs); `0800ACB0` (no message) not read; other member classes not measured |
| `0800AE7A` (21 callers) | type walk, recursive | `class_of`, `same_type` | FITTED |
| `0800B100` | compatibility: ILLEGAL DATA TYPE (`0800B1E9`), warning path `080050C9` | `value_fits` | FITTED |
| `0800B455` (12 callers) | class check: the class (bits 1CH-1FH of +4) against the one asked for; else ILLEGAL DATA TYPE "<type name>" (descriptor `0800A21C`, `0800B469`-`0800B474`), the error goes up | `type_constant_operand`, `range_types_refused` | READ 2026-12-13 (`k4-g-routines-2026-12-13.md`; dcl/K4P108, K4P300, K4P313-K4P319); not all 12 callers followed |
| `0800FEC8` | index check: a class other than 4, 5, 7 gives WARNING ILLEGAL DATA TYPE (`0800FEE8`, descriptor `0800A92C`, `080050C9`); class 4 not INTEGER gets a conversion node | `postfix_index` (ND-500 target; F gives no warning) | READ and BUILT 2026-12-13 (dcl/K4P287-K4P289, K4P320-K4P323); six of its seven callers not followed |
| `0800FC5B` | MONITOR_CALL: INVALID MONITOR CALL NAME (`0800FCF2`), THE MON-CALL-NAMES FILE WAS NOT FOUND (`0800FD0C`), INVALID PARAMETER LIST (`0800FDE6`) | `monitor_call_name` | FITTED |
| `0800CFB4` | set constant: SET MEMBER OVERLAP (`0800D115`) | `check_set_constant`, `check_members` | FITTED |
| `0800B69B` (38 callers), `0800B79A` (49), `0800C16C`, `0800B6D1` | integer constant node, typed node (real = entry `080114AC`), string node | lexer + `parse_operand` | FITTED |
| compile-time folding | where the real compiler folds: not read | `eval` (`parse.c` about line 975), `fold_constants` (`lower.c` about line 1020) | FITTED |

### 5. Which expression statements escape EXPRESSION DOES NOT STORE A VALUE

Read in `0800D33C` (tests at `0800D440`-`0800D4CC`): no warning when the top of the tree is `++`
or `--` (kinds 54, 55), a class-B node, or an operation code 01, 02, 1B, 1C, 2B, 2C, 27, 1D-1F,
33 or 30. Those are `=:`, `:=:`, RETURN, both ERRETURNs, OUTPUT, INPUT, OPEN, CALL and the other
op-27 routines, INSERT, APPEND, REMOVE, DISPOSE and BIT. A candidate, not traced to a probe:
LEX54's ILLEGAL DATA TYPE without a name is the no-name branch `0800A74A` of version selection.

### 6. The operator table, from the symbol entries of the .dom

Priority is +24H bits 1A-1D, operation code bits 14-19; "xn" is the number of versions on the
+28H chain. The scan that found these entries can miss some (it missed SUCC, BIT_SIZE, `++` and
`--` until they were looked for by name), so the table may be incomplete.

| Name | Kind | Class | Prio | Op |
|---|---|---|---|---|
| `=:` | 39 | B | 1 | 01 |
| `:=:` | 3A | B | 1 | 02 |
| RETURN | 04 | B | 1 | 1B |
| ERRETURN (two entries) | 04 | B | 1 | 1C, 2C |
| OR x5 | 04 | B | 2 | 0D |
| XOR x5 | 04 | B | 2 | 0B |
| AND x5 | 04 | B | 3 | 0C |
| NOT x5 | 04 | B | 4 | 0E |
| IN x3, NIN x3, NIP | 04 | B | 5 | 17, 18, 18 |
| INSERT, APPEND, REMOVE | 44, 46, 45 | B | 5 | 1D, 1E, 1F |
| `>` x9 | 04 | B | 6 | 0F |
| `<` x9 | 04 | B | 6 | 10 |
| `=` x10 (first entry kind 3B) | 3B, 04 | B | 6 | 11 |
| `>=` x9 | 04 | B | 6 | 12 |
| `<=` x9 | 04 | B | 6 | 13 |
| `><` x10 | 04 | B | 6 | 14 |
| `,` | 34 | B | 6 | 2E |
| `:` | 33 | B | 7 | 2F |
| `+` x5 | 04 | B | 8 | 03 |
| `-` x5 | 04 | B | 8 | 04 |
| SHIFT x3 | 04 | B | 8 | 0A |
| `*` x5 | 04 | B | 9 | 05 |
| `/` x5 | 04 | B | 9 | 06 |
| prefix `-` | 04 | B | 10 | 07 |
| `++`, `--` | 54, 55 | B | 10 | 03, 04 |
| `**` x4 | 04 | B | 11 | 34 |
| MOD x3 | 04 | B | 11 | 08 |
| ABS x6 | 04 | B | 11 | 09 |
| FORCE, CONVERT | 40, 41 | B | 11 | 00 |
| MININDEX, MAXINDEX, DIMCONST | 42, 43, 04 | B | 11 | 20, 21, 22 |
| NEW | 4A | B | 11 | 23 |
| SIZE, BIT_SIZE, BIT_POSITION | 47, 48, 49 | B | 11 | 25 |
| OUTPUT x5, INPUT x4, OPEN, CLOSE, BLOCKSIZE, FILESIZE x2, MARKSTACK x2, MONITOR_CALL | 04 | B | 11 | 27 |
| BIT | 04 | B | 11 | 30 and 15 |
| NBIT x2 | 04 | B | 11 | 16 |
| SUCC, PRED, DISPOSE | 04 | B | 11 | 31, 32, 33 |
| `(` | 30 | 0 | 13 | 00 |
| `.` | 35 | B | 13 | 1A |
| ADDR, IND | 3E, 3F | B | 14 | 19, 29 |
| CALL, ARRAY, ASSERTFA | 04 | B | 14 | 27, 2D, 28 |
| `:=` | 38 | 0 | 0 | 00 |

Types (all kind 03), by class: 2 VOID, 4 INTEGER, INTEGER1, INTEGER2, INTEGER4, BYTE; 5 REAL,
REAL8; 6 BOOLEAN; 7 ENUMERATION; 9 BITS, BYTES; A record; D LABEL; B PROGRAM. Constants: TRUE and
FALSE (class 6), NIL (class 8). ERRCODE is kind 04, class 4.

Where `src/fe` differs from this table:
- INISTACK is keyword kind 11 in the real compiler, not a priority-14 routine as in `predeclare`.
- `,`, `++` and `--`, RETURN and ERRETURN, CALL, ARRAY, ASSERTFA, NIN, NIP, NBIT and DIMCONST are
  not in `predeclare` (`parse.c`, about line 934).

### 7. Count and gaps

Over the rows above (counted row by row 2026-12-13): READ 1, FITTED 27, BUILT 1, MISSING 6, not read or not checked 4 (2026-12-13:
the IN row `08011249` is BUILT, PLANC084; the MININDEX/MAXINDEX row keeps FITTED, its two messages
built, PLANC085 and PLANC080). The MISSING ones that matter most: version selection `0800A1BA`
with the match `0800AA14`, the catcher `0800E41E`, the end-of-expression check `0800FBE2`, `,`
as an operator, and the message INCONSISTENT DIMENSIONS of a range index (`0801071D`); ARRAY INDEX OUT OF
RANGE is built (PLANC089, 2026-12-13). Built since this list was written: MULTIDIMENSIONAL ARRAY NOT ALLOWED HERE
(PLANC084, probes dcl/K4P161-K4P166), INCONSISTENT DIMENSIONS and UNABLE TO EVALUATE ... "<name>"
of MININDEX/MAXINDEX (PLANC080, PLANC085, 2026-12-13) and DOT NOTATION ... NOT A RECORD COMPONENT
(2026-12-12).

Not covered: the inside of `0800E63B`, `0800F451` (all but the operator-word target), `08010075`
and `0800A1BA` past the structure above; what `08008F9C` and `08008E2C` mean (the second looks
like the `$` expression); symbol kinds 36 and 37; `0800B455` and `080213A4` (21 callers); where
the real compiler folds constants.
