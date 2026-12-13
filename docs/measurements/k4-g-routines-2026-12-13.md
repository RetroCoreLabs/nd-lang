# PLANC-500 G: four routines of the K4 row read (2026-12-13)

Read in `nd500/planc-500-g00.asm`. To find data addresses in `nd500/planc-500-g00.dom`, the file offset is
the address minus `07FD9000`. This rule was checked on the text of MISPLACED STATEMENT: it is at address
`080090A4` and at file offset `300A4`. Probes are in `tests/oracle/dcl` (G) and `tests/oracle100-fe` (F).

## 0801C462 - the statement of symbol kind 37H: the inline assembler (`$*` lines)

- **Where kind 37H comes from.** The word reader `0800BF1A` calls the character reader `08000DEF` and
  jumps through the table `0800A284` on the class that reader returns. Class 5 builds a text symbol
  (`0800C02D`, buffer descriptor `0800A26C`, `0800C16C`) of kind 3CH, which is a string. Class 6
  (`0800C051`, descriptor `0800A278`) builds the same kind of text symbol: the count is at +20H and the
  text from +24H. It sets kind 37H at `0800C06E`-`0800C073`. Class 6 comes from the `$` command reader
  `08002203`. No keyword in the keyword table (file offsets `3ABE6`-`3BE48`) has kind 37H.
- **What 0801C462 does.** It takes the symbol (b.14H). It calls `0801C087` twelve times with 0 to 11
  (`0801C4B3`-`0801C4C8`). Then it calls `0801F2E5`, which copies the symbol's text and count into the
  record at `0800E120`. It then reads that text again with a symbol reader of its own (`0801DB74`), and it
  goes on until kind 3BH. That is a line of ND-500 assembly.
- **Messages.** An error number in `0800E13C` is looked up by `0801DAB6` in a table of 20 entries at
  `0800DE28`, 16 bytes each. The table holds BAD IDENTIFIER, ILLEGAL REFERENCE(S), BAD NUMBER, BAD SEGMENT
  SPECIFICATION, ILLEGAL EXPRESSION, OPERATION UPON WRONG DATA TYPE, CODE BUFFER FULL, RANGE EXCEEDED, SYNTAX
  ERROR IN GENERAL OPERAND, WRONG REGISTER TYPE, ILLEGAL LENGTH SPECIFIER, ILLEGAL DISPLACEMENT, ILLEGAL DATA
  REFERENCE, ILLEGAL GO DESTINATION, ILLEGAL DATA TYPE, ILLEGAL ADDRESS MODE, BAD OPERAND, TOO MANY OPERANDS,
  MISSING OPERAND(S) and OPERATION NOT RECOGNIZED. A number not in the table gets the descriptor
  `0800FD88`. The text is raised through `0800500A` with code 0 (`0801C481`-`0801C49E`).
- These are the inline assembler messages, and ours builds them already (`docs/measurements/inline-asm500-2026-10-21.md`,
  `BUGS.md` A1, PLAN row D4). Nothing new is built here. Not read: what `0801C087` sets up 12 times.

## 0801D290 - the Symbolic Debugger information of one symbol (only with $DEBUG-MODE ON)

- **When it does anything.** At `0801D296` it tests `080070E0` and does nothing when that word is 0.
  `080070E0` is written in one place only: `08002C13` in the `$` command reader. That code is case 12 of
  the command jump table `08008778`. Command number 12 is DEBUG-MODE: its record is at file offset `2EC9C`
  and its text at `08007F6D` is `DEBUG-MODE <ON/OFF>`. The word gets the ON/OFF value from `08001EC2`.
- **What it does.** On the first call (`0800B508` is 0) it writes a header record through `0801CBDC`
  (length B8H, descriptor `0800C2B8`). Then it walks the symbol: kind 3 is a type, and it looks at the
  classes 8, 9 and 0BH in bits 1CH-1FH of +4 and at bit 40H of byte +31. It calls itself for the parts (9
  calls), and it writes records through `0801CBDC` (15 calls), `0801D1AD`, `0801A1EE` and `0801AF75`. It is
  611 lines long and calls `0800500A` nowhere, so it **gives no message**.
- Ours writes no debug information (`directives.inc`, the DEBUG-MODE comment), so there is nothing to
  build here.
- **Measured with it: $DEBUG-MODE in module-library mode.** At `08002BE0` the DEBUG-MODE command first
  tests bit 7 of `0800710C`. When the bit is set it gives ILLEGAL COMMAND IN MODULE-LIBRARY-MODE (descriptor
  `080085CC`, text `080085A4`). Probe dcl/K4P280 has `$MODULE-LIBRARY-MODE ON` and then `$DEBUG-MODE ON`
  inside the module. **G:** `3 *** ERROR - ILLEGAL COMMAND IN MODULE-LIBRARY-MODE`. **F:** no message
  (0 DIAGNOSTICS). This difference is in `docs/real-compiler-faults.md`. Ours refuses `$MODULE-LIBRARY-MODE
  ON` by name, so K4P280 is in no MANIFEST.

## 0800FBE2 - the end of an expression

`0800C618` puts the symbol back. If the result node (b.44H) has no entry (+0AH is 0, `0800FBF2`), the node
is cleared (b.3CH) and MISPLACED STATEMENT "" is given (descriptor `0800A8B8`, code 0, through `0800500A`).
The error goes to the expression catcher `0800E41E`. Otherwise the node is returned. Ours gives
MISPLACED STATEMENT "" already for the stored probes (for example dcl/DCL35, K4P14, K4P93-K4P95, K4P100,
K4P114; all equal). Not traced: which of those probes reach it through this site and which through
another site.

## 0800FB98 - a name of kind 0 or 1 behind an operand

If `08008E2C` is 0, which means the reader is not inside a `$` command expression, the routine gives NOT
PREVIOUSLY DECLARED "<name>" (descriptor `0800A74C`, with the node in b.20H) through `0800500A`, and the
catcher is `0800E41E`. Inside a `$` command (`08008E2C` is set at `0800C089`, in the word reader's class 8 case, around the
expression read by `0800E416`; which `$` command that case is was not read) it takes the entry `0801147C`, which is FALSE, through `0800C62C` and goes on. No new probe:
ours gives NOT PREVIOUSLY DECLARED behind an operand on the stored probes. The FALSE value inside a `$`
command is not measured here.

## The qualifier check in the other walked places (read and measured 2026-12-13)

- **ELSIF.** The IF handler reads the IF condition and every ELSIF condition with the same routine,
  `0800D54B` (called at `08009627` for IF and `08009691` for ELSIF). That routine reads the expression
  (`0800E416`), checks its type and goes on to `08011C37`, which calls the walker `080116EF`. Its other
  two callers are the WHILE handler `08009D1F` (`08009D4E`) and `0800A029` (`0800A040`; which statement
  that one reads was not checked). So a component of an open record in IF, ELSIF and WHILE conditions is
  checked the same way; ASSERT gives the same on the probe below. Probes dcl/K4P281 (two ELSIF conditions, one with `b + a`: the message names B,
  the first component read) and K4P282 (WHILE in a DO, ASSERT): equal on G and F.
- **The FOR ranges.** A component met only in a range gets the same as a component as the control
  variable (K4P106): QUALIFIER REQUIRED for it, and the ENDFOR on the next line closes the loop with no
  message. Probe dcl/K4P284 (`FOR i IN a:3 DO`, `FOR i IN 1:b DO`): equal on G and F.
- **The CASE selector.** The CASE handler reads its selector at `080097C9` and walks it at `0800983D`. The
  handler has no catcher, so the CASE is given up as after a selector error at the end of the statement:
  the INCASE line gives MISPLACED STATEMENT "INCASE", ILLEGAL SYNTAX "INCASE", MISPLACED STATEMENT "" and
  EXPRESSION DOES NOT STORE A VALUE, and the ENDCASE line MISPLACED STATEMENT "ENDCASE" and ILLEGAL SYNTAX
  "ENDCASE" (probe dcl/K4P283, 21 messages on G). PLANC-100 F gives the same first 21 messages, then 255
  times REQUIRE ELSE OR ALL POSSIBLE VALUES USED IN INCASE PARTS for the second CASE (`CASE 1` with one
  INCASE and no ELSE). That is in `docs/real-compiler-faults.md`, and K4P283 is in the G MANIFEST only.
- Built in `parse.c`: `parse_if_statement` (ELSIF), `parse_for_statement`, `parse_case_statement`.
  Still refused by name: a component in a statement inside a construct whose own expression is kept from
  before the statement (`parse_var_operand`). Which construct still gets there after this round was not
  probed.

## ILLEGAL COMMAND IN DEBUG-MODE (read and measured 2026-12-13)

- The text is at `0800863C` and its descriptor is at `0800865C`. It is used in one place only: `08002F38`,
  in case 17 of the command jump table `08008778`. The command records (20 bytes each: flag, case number,
  text address, 0, length - 1) give case 17 = MODULE-LIBRARY-MODE, case 16 = LIBRARY-MODE and case 12 =
  DEBUG-MODE.
- `08002F2E`: when `080070E0` (the DEBUG-MODE ON/OFF word, see 0801D290 above) is not 0, the message is
  given through `080035A8`, and the code jumps to `08002F6D`. That jump goes past the ON/OFF reader
  `08001EC2` and past the set of bit 7 of `0800710C` (`08002F65`), so the command is not carried out.
  LIBRARY-MODE (case 16, `08002F17`) has no such test.
- Probe dcl/K4P285 (`$DEBUG-MODE ON` before the module, `$MODULE-LIBRARY-MODE ON` inside it):
  **G:** `3 *** ERROR - ILLEGAL COMMAND IN DEBUG-MODE`, 1 diagnostic. **F:** no message. This is the
  mirror of K4P280. Built: `debug_mode` in the parser, `PLANC_D_COMMAND_IN_DEBUG_MODE` (PLANC091),
  `directives.inc`, on the ND-500 only. On F the command is taken, so ours refuses it there by name, as
  before. K4P285 is in the G MANIFEST.

## What 0801C087 sets up (read 2026-12-13, not traced)

- `0801C087(n)` takes word n of the table at `0800B6F0` (`0801C08F`). If that word is 0, it does nothing.
  The table is written at the sites listed by `grep 0x800B6F0` (for example `08014B59`, `08014CB3`: a node
  is put in; `080135BC`, `08013CDE`, `0801430E`: the word is cleared). At `08014305` the call is followed
  at once by the clear of the same word (`0801430E`).
- For an entry with a node, the routine looks at the node's kind and class (class 8 and byte +8 bit 2 at
  `0801C0BB`-`0801C0D4`), builds a node (`080114DE`, kind 6 put in at `0801C0F1`), calls `0801C1FE` and
  `0801A533`, and writes bytes into a buffer at b.34H (`0801C146` on: FDH, 20H, ...).
- Not read: what the table holds and what the routine is for. The bytes it writes were not decoded as
  ND-500 instructions, and no trace was taken. Ours makes no code for `$*` lines through this path, so
  nothing is built.

## 0800A1BA, 0800AA14: the six ILLEGAL DATA TYPE sites (read and traced 2026-12-13)

- `0800A1BA` is 760 lines long and has four callers (`0800E8B0`, `0800F3E3`, `0800F572`, `08010846`). Its
  first part (byte +30 of the operator entry = 3FH, `0800A1C7`) walks the operand list (next at +0EH) and
  puts a new node made by `0800B79A` (arguments 3 and 8; bit 19H of +8 set; then `0800C884`) in front of
  operands of class 9 or 0AH, or class 5 with +24 above 6. At `0800A31F` it takes the operation code
  (bits 14H-19H of +24 of the operator entry) and sends codes 17H, 2EH and 2FH to `0800AA14`
  (`0800A342`-`0800A355`). `0800ACB0` (119 lines) raises no message and calls itself; not read further.
- All six descriptors point at the same text, ILLEGAL DATA TYPE (`08009040`, length 10H).
- **Which site gives which message.** Every stored G probe whose `.diag` has ILLEGAL DATA TYPE (252 of
  them) was compiled again with an nd500x instruction trace (`TRACEF`, planc500-oracle.sh) and the six
  addresses were counted in the trace; for TYP05 and the new probes the order of the hits was matched to
  the order of the messages. Many probes give ILLEGAL DATA TYPE through none of the six (BE25, ADP03,
  DCL41, GOP01, K4P108 and others): those come from other routines, not read here.

| site | descriptor | when (read) | message | probes |
|---|---|---|---|---|
| `0800A47A` | `0800A0FC`, node name | code 11H or 14H, both operands class 0AH, `0800B100` gives 0 | the operator, `"="` | TYP05 line 49 (`v1 = v2`, records of two types) |
| `0800A731` | `0800A108`, node name | no version of the operator fits the operands (loop `0800A3E8`-`0800A71B` leaves b.1C = 0) and bit 0 of byte +9 of the operator entry is 1 | the operator: `"<"`, `"+"`, `"OUTPUT"`, `"INPUT"` | RK01, IN03, DCL24, DCL28, K4P136, K4P143, K4P147, TYP05 lines 37-46, 50, 56 |
| `0800A74A` | `0800A114`, code 0 | as above, bit 0 of byte +9 is 0 | ILLEGAL DATA TYPE with no name | DCL34, NMA5, SMD11, STD07, STE03 and the other STE/STP probes, LEX54, CSX22, TYP10 |
| `0800AAE0` | `0800A120`, node name | IN (code 17H): see below | `"IN"` | STL05, TYP05 lines 59 and 62, TYP13, TYP15, K4P302-K4P305, K4P308-K4P310 |
| `0800AB59` | `0800A12C`, node name | "," (code 2EH): see below | `","` | ADP10, K4P312 |
| `0800ABF3` | `0800A138`, node name | ":" (code 2FH): see below | `":"` | K4P297, K4P298, K4P301, K4P306, K4P307 |

- In `0800AA14` b.28 is the class (bits 1CH-1FH of +4) of the left operand's type, b.2C that of the right.
  The class numbers 4 (integer), 7 (enumeration) and 0CH (the set a range or a list stands for) are
  named here from the probes only; class 9 is in the same tests and was not identified.
- **":" (code 2FH, `0800ABB2`-`0800ABF3`).** A left class 4 or 7 wants a right class 4 or 7, the same class,
  and for two enumerations `0800AE7A` not giving `08011464` (one type); else the message. A left of another
  class goes to `0800AC28` (read in the next section): `x IN (1.0:2.0)` gives ILLEGAL DATA TYPE "REAL"
  (K4P300) through none of the six sites. The range node then gets a new type of class 0CH (`0800B79A` with 3, 0CH) whose
  member is the left operand's type (`0800AC08`-`0800AC22`). The check is made wherever ":" is read:
  `i : red =: i` (K4P306) and `IF i IN (1:red) THEN` (K4P307) give the same message, and the error ends
  the statement (one message; the IF goes on).
- **"," (code 2EH, `0800AAF8`-`0800ABA5`).** For an operand of class 0CH its member's class is taken
  (b.30, b.34). When they differ and both raw classes are 4, 7 or 9, it is taken; else the message
  (`(1:2, red)`, K4P312; `(1, red)` is taken, TYP05 line 64). The "," node's type: the left's when the
  left is class 0CH (`0800AB6E`), else the right's when the right is (`0800AB7B`), else a new class-0CH
  type of the left's type (`0800AB88`). So a list stands for a set of its first member's type.
  ADP10 (`ia(2,3,4)`, an index list) gives "," here too; by the rule above the classes of `(2,3)` and `4`
  are the same, so how the index list is built was not read (ours already matches ADP10).
- **IN (code 17H, `0800AA52`-`0800AAE0`).** A left of class 4 takes a right of class 4 or 9, or class 0CH
  with a member of class 4 or 9 (`0800AA6B`-`0800AA88`). A left of class 7 takes a right of its own type
  (`0800AA8F`) or class 0CH with a member `0800AE7A` finds of its type. Else the message: `c IN fs` with
  fs a SET of another enumeration (K4P308), `c IN (apple, red)` (K4P309), `i IN (apple, 1)` (K4P310),
  `c IN (apple:pear)`, `i IN (red:green)`, `c IN (1:2)`, `c IN (red, apple:pear)` (K4P302-K4P305);
  `c IN (red:green, apple)` is taken (K4P311).
- **Built:** `range_types_refused` (types.inc, called in `binary_step`) for ":" with integer and
  enumeration operands and a REAL on the right; `in_list_base` and the IN branch of `check_std` for the
  member type of a list or range and the "," check. Only integer and enumeration members are checked;
  other classes in a list are not measured and not checked. K4P300: see the next section.
- **Index lists.** `ma(1, x)`, `ma(1, 2, 3)` and the like on a one-dimension array give only MORE
  SUBSCRIPTS THAN IN THE ARRAY DECLARATION on G, F and ours (K4P286, K4P290-K4P295; no site hit). With a
  BOOLEAN, a pointer or a record as the first index (K4P287-K4P289) G gives first a WARNING ILLEGAL DATA
  TYPE "BOOLEAN" / "" / "REC" (none of the six sites; `0800FEC8`, next section) and F gives no
  such warning; built in the next section.

## 0800E41E - the general expression catcher (read 2026-12-13)

The catcher of the expression reader `0800E416` (`entd` at `0800E41E`) keeps the symbol kind in b.3CH. While
the kind is below 18H or above 2FH (`0800E424`-`0800E42D`) it reads the next symbol (`0800BF1A`). At a
symbol of kind 18H to 2FH it puts it back (`0800C618`), clears `08008F44` (the result node of the
expression), calls `08014227` (which clears `0800B6B8` only) and passes the error up (`retk`, `0800E455`).
This is what ours does already (`expression_catcher_skip`, `stops_catcher` in `parse.c`, where the kinds are
listed). What `0800B6B8` holds was not read. Nothing new is built.

## "," as an operator (read 2026-12-13)

- The word reader gives "," the entry `08011484` and symbol kind 34H (`0800C111`-`0800C118`), beside "("
  (`08011494`, 30H) and ")" (`08011498`, 31H). Its operation code is 2EH; its version check is the ","
  part of `0800AA14` above (site `0800AB59`).
- `08008D92` is in `08008D5B` (callers `08008D41`, `08008F8F`), which reads "(" (`0800C67E` with 30H),
  then puts the "," symbol back in front of the input (`0800C62C`: a list of put-back symbols at
  `08008FA8`), calls `08008E50` and wants ")" (`0800C67E` with 31H). Which declaration form this is was not
  read (the jump through `08009E68` on the class at `08008D7F` was not followed).

## 0800AC28, 0800FEC8 and the "," start value (read 2026-12-13, second round)

- **":" with a left operand that is not an integer or enumeration (`0800AC28`).** `0800ABB8`-`0800ABC0`
  send it here. `0800B455` is called with class 8 (a pointer) and the left operand's type (`0800AC28`-
  `0800AC2F`), then with class 8 and the right operand's type (`0800AC36`-`0800AC3D`). `0800B455` compares
  the class (bits 1CH-1FH of +4 of the type) with the one asked for and, when they differ, gives ILLEGAL DATA
  TYPE with descriptor `0800A21C` and the type's name (`0800B469`-`0800B474`, raiser `0800500A`); the error
  goes up (`ifkret`), so the right operand is not checked after a left that failed. K4P300 traced on G: one
  hit each of `0800AC28`, `0800B455`, `0800B469`. Two pointers go on to `0800B32E` (twice) and `0800B5AB`
  (not read).
- Also read: a left integer or enumeration with a right operand of any class other than 4 and 7 goes to the
  ":" message (`0800ABC2`-`0800ABCA` to `0800ABF1`).

| probe | line | G and F (the same) |
|---|---|---|
| K4P300 | `x IN (1.0:2.0) =: f` | ILLEGAL DATA TYPE "REAL" |
| K4P313 | `b : TRUE =: b` | ILLEGAL DATA TYPE "BOOLEAN" |
| K4P314 | `x : 1 =: x` | ILLEGAL DATA TYPE "REAL" |
| K4P315 | `r : r =: r` | ILLEGAL DATA TYPE "REC" |
| K4P316 | `ip : 1 =: ip` | ILLEGAL DATA TYPE "INTEGER1" |
| K4P317 | `ip : ip =: ip` | IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD "IP" |
| K4P318 | `f IN (x:x) =: f` | ILLEGAL DATA TYPE "REAL" |
| K4P319 | `i : ip =: i` | ILLEGAL DATA TYPE ":" |

- **Built:** `range_types_refused` (types.inc) gives which message, and `binary_step` (parse.c) names the left
  or the right operand's type with `type_named_message`; `type_name` now gives "REAL" for a plain REAL
  (FB26, K4P300, K4P314; REAL8 not measured). Not built: two pointers (K4P317, `0800B32E`/`0800B5AB` not
  read; not in a MANIFEST).

- **The index warning (`0800FEC8`).** The index routine `08010075` calls `0800FEC8` for the index node
  (`0801008E`; the only one of the seven callers hit in the K4P287 trace; the others, `0800DAEE`, `08010062`,
  `08010289`, `080104BE`, `0801063C`, `08010653`, not followed). It takes the class of the node's type
  (+0AH) and, when it is not 4, 5 or 7 (`0800FED3`-`0800FEE4`), gives ILLEGAL DATA TYPE with descriptor
  `0800A92C` through the warning raiser `080050C9`, and goes on. For class 4 whose type is not INTEGER's
  (`08011468`) a conversion node is put in (`0800FF1D`-`0800FF45`). PLANC-100 F gives no warning.

| probe | line | G | F |
|---|---|---|---|
| K4P287 | `ma(b, 1) =: n` | WARNING "BOOLEAN", MORE SUBSCRIPTS | MORE SUBSCRIPTS |
| K4P288 | `ma(ip, 1) =: n` | WARNING "", MORE SUBSCRIPTS | MORE SUBSCRIPTS |
| K4P289 | `ma(r, 1) =: n` | WARNING "REC", MORE SUBSCRIPTS | MORE SUBSCRIPTS |
| K4P320 | `ma(x, 1) =: n` | MORE SUBSCRIPTS | MORE SUBSCRIPTS |
| K4P321 | `ma(r) =: n` | WARNING "REC" | nothing |
| K4P322 | `ma(b) =: n` | WARNING "BOOLEAN" | nothing |
| K4P323 | `ma(x) =: n` | nothing | nothing |

  So a REAL index is taken; the class number of REAL was not read. **Built** in `postfix_index` for the
  ND-500 target: BOOLEAN, pointer, record, and by the code set and array (not measured).

- **The "," start value (`08008D85`).** `08008D5B` is the reader of the start value of a data-element that
  is not an array; its jump through `08009E68` goes by the class of the type, and class 10 (a record) goes to
  `08008D85`: "(", the "," put back, the list `08008E50`, ")" (the table is in the comment above
  `sv_list` in parse.c, read from the domain file earlier). So that path is the start value of a record
  data-element. Nothing new is built.

- **`0801C087`.** Read and traced in the third round below (37 callers, not ten).

## ":" with two pointers, 0800B32E (read and traced 2026-12-13, third round)

- The texts: descriptor `0800A204` is IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD (`0800A1D4`),
  `0800A1C8` and `0800A210` are IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD COMPONENT (`0800A18C`); the
  length word of a descriptor is the length less one (ILLEGAL DATA TYPE: 10H for 17 characters).
- After the two pointer checks of `0800B455` (`0800AC28`-`0800AC43`), `0800AC44`-`0800AC87` call `0800B32E`
  twice with the right operand's name (b.24) and 1: first with +18 of the left operand (the type it points
  at), then with +18 of the right operand. Then `0800B5AB`.
- `0800B32E` (type in b.14, name in b.18): the kind of the name (+4, `0800B33B`) must be 4, else NOT A
  RECORD COMPONENT (`0800B341`; never hit in the probes); the class of the type (bits 1CH-1FH of +4) must
  be 3 or 0AH (a record), else NOT A RECORD "<name>" (`0800B369`); then the loop `0800B3EE`-`0800B41F`
  looks for a component of that name (10 characters, scopa `0800B40F`): found, `0800B454` returns; not
  found, NOT A RECORD COMPONENT "<name>" (`0800B440`). Every error goes up at once (ifkret).
- Traced on G (nd500x, counts of the sites in the compile trace): K4P317 and K4P330: one call, `0800B369`;
  K4P326 and K4P329: one call, `0800B440`; K4P336: the first call passes (`0800B454`), the second gives
  `0800B369`; K4P341: the first passes, the second gives `0800B440`.
- Not read: what class 3 is; the branch at `0800B37D` on b.1C and `08008E00` (`0800B3A1` never hit); the
  walk `0800B3B2`-`0800B3DB`; `0800B5AB`.
- A record component's name standing alone on the right of ":" is an operand there with its type, not
  QUALIFIER REQUIRED (K4P336-K4P340, K4P356); alone as a statement it is QUALIFIER REQUIRED (K4P354,
  K4P355).

| probe | line | G and F (the same) |
|---|---|---|
| K4P324 | `ip : ip2 =: ip` | NOT A RECORD "IP2" |
| K4P325 | `ip2 : ip =: ip` | NOT A RECORD "IP" |
| K4P326 | `rp : rp =: rp` | NOT A RECORD COMPONENT "RP" |
| K4P327 | `f IN (ip:ip) =: f` | NOT A RECORD "IP" |
| K4P328 | `rp : rp2 =: rp` | NOT A RECORD COMPONENT "RP2" |
| K4P329 | `rp : ip =: rp` | NOT A RECORD COMPONENT "IP" |
| K4P330 | `ip : rp =: ip` | NOT A RECORD "RP" |
| K4P331 | `INCASE ip:ip` | G: WARNING OUT OF RANGE, NOT A RECORD "IP"; F: the same and then 256 times REQUIRE ELSE OR ALL POSSIBLE VALUES USED IN INCASE PARTS (258 diagnostics) |
| K4P332, K4P333 | `rp : rp =: i`, `rp : rp` | NOT A RECORD COMPONENT "RP" |
| K4P334 | `rp:a : rp =: rp` | ILLEGAL DATA TYPE "INTEGER" |
| K4P335 | `ip : ip` | NOT A RECORD "IP" |
| K4P336, K4P337, K4P340 | `pp : q ...` (q: INTEGER POINTER in pp's record) | NOT A RECORD "Q" |
| K4P338 | `pp : a =: i` | ILLEGAL DATA TYPE "INTEGER" |
| K4P339 | `ip : q =: ip` | NOT A RECORD "Q" |
| K4P341-K4P344 | `op : q ...` (q: pointer to a record with no q) | NOT A RECORD COMPONENT "Q" |
| K4P345, K4P348, K4P349 | `h : nxt =: p`, `h : nxt : nxt =: p`, `h : nxt =: i` (a list of node) | ILLEGAL SYNTAX ":" |
| K4P346 | `h : h =: p` | NOT A RECORD COMPONENT "H" |
| K4P347, K4P350-K4P353 | `IF p IN (h:nxt) THEN 1 =: i` | no message; prints 1 for p = NIL (never set), ADDR n2, ADDR n3, NIL, h |
| K4P354, K4P355 | `q =: ip`, `a =: i` | QUALIFIER REQUIRED FOR THIS RECORD COMPONENT |
| K4P356 | `i : q =: i` | ILLEGAL DATA TYPE ":" |
| K4P357 | `ip : zz =: ip` | ILLEGAL SYNTAX "ZZ" |

- **Built:** `range_types_refused` / `range_dot_check` (types.inc), the messages in `binary_step` (parse.c,
  by the right operand), and a component name as the right operand of ":". A right operand that is not a
  plain name is refused by name (not measured). K4P324-K4P346, K4P348, K4P349, K4P354-K4P357 in both
  MANIFESTs (K4P331 in the G one only). Not built: the IN test with a pointer range that passes the checks
  (K4P347, K4P350-K4P353: ours refuses it in the lowering; the real compiler gives TRUE for every pointer
  measured, real-compiler-faults.md), in no MANIFEST.

## 0801C087 (read and traced 2026-12-13, third round)

- 37 call sites (`grep 'call.*0x801C087'`), from `08014305` to `0801C4BA`, not ten.
- `0801C087(n)` takes word n of the table at `0800B6F0` (`0801C08F`); 0 does nothing (`0801C099`). The
  routine ends by clearing word n of `0800B6F0` and of `0800B720` (`0801C1EF`, `0801C1F7`). `0801C1FE`
  clears the words 4 to 11 (loop `0801C212`-`0801C22D`) that hold the same node as word n of the first one.
  The values of n seen at the entry (I2 after `0801C08D`) in the traces: 3 to 8 and 0CH.
- For a node of kind 0 (bits 1CH-1FH of +4), +6 zero and bits 18H-1BH not 0CH, whose type (+0AH) is of
  class 8 (a pointer) with byte +8 AND 2 not 0, and byte +5 of the node AND 1 not 0: a new node of kind 6
  (`080114DE`, `0801C0F1`) is put in and b.30 set; otherwise b.30 is 0 (`0801C111`). Then `0801C1FE` and
  `0801A533` are called for every node that passed the first tests.
- b.30 set and n = 4: the bytes FDH 20H F4H 00H are written to b.34 (`0801C146`-`0801C15B`) and given to
  `0801C521` with 8CH and a descriptor of b.34 with 7 in its third word (`0801C15E`-`0801C171`). In the
  disassembly of this same file FD 20 is the prefix of BY BMOVE (`0800B341`: FD 20 C4 ... by bmove) and
  F4 dd an operand r1.(dd) (`0800B45F`: F4 04 is r1.(0x4)), so the four bytes are the start of BY BMOVE
  with r1.(0) as its first operand; the other operands are not in these bytes. Then `0801AF75` twice and
  `08014501`. Not traced: no probe of the four traced reached `0801C0D6`.
- Otherwise n = 3 gives the word FC09H; other n give (n AND 3) plus the word of the table at `0800B040`
  (1CH, FC10H, 20H, 24H) indexed by what `0801A533` returned in W1 (`0801C1A5`-`0801C1BD`); that word and
  the node go to `0801AF75`. Traced in BE26 (one pass, from `080163D2`): n = 4, the node's type of class 4,
  W1 = 2, the word 20H.
- Traced: K4P347 (27 entries), BE18 (337), BE19 (295), BE26 (343); only BE26 got past the first tests,
  once. Not read: what `0801A533`, `0801AF75`, `0801C521` and `08014501` do, so what the table holds was not
  read either (the n are not shown to be register numbers). Nothing is built: ours has its own back end.

