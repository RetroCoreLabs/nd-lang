# A name that is not declared, in PLANC-500 G (read and measured 2026-10-15)

Read in `nd500/planc-500-g00.asm` (addresses in hex), checked against the real compiler's output
in `tests/oracle/`. A "name that is not declared" is a word the scanner finds in no scope: the
symbol reader `0800BF1A` gives it symbol kind 01.

Marks: **READ** = the instructions were followed in order. **MEASURED** = a probe shows it.
**Not verified** = said so where it applies.

How the data was read: the message texts and the jump tables are in the DATA space of
`nd500/planc-500-g00.dom` (the disassembly shows only the program space and decodes a few data
bytes as code). Data address A is at file offset `A - 08000000 + 27000`. A message descriptor is
address, 0, last index; the text address points into the same data space.

New probes, all in `tests/oracle/dcl/` with their `.diag`: UNK01, UNK02, UNK03, UNK04, UNK05
(the programs are listed in section 8).

## 1. Summary of the rules

1. **Which path an unknown name takes depends on the parse state `08008E24`, nothing else.** The
   statement list reads the name (kind 01), the order check lets it through and changes nothing,
   then `0800469A` puts the symbol back and tests the state (`080046A8`): state 4 goes to the
   expression statement `0800D33C`, any other state (1, 2, 3) goes to the declaration `080063D4`.
   READ; MEASURED (section 8).
2. **State 1-3 (module level, and the first statements of a routine body while the state is 3):**
   the name is read as the TYPE of a declaration. A new type entry is made for it, the message
   NOT PREVIOUSLY DECLARED "name" is given, and the declaration goes on with a type that is an
   error marker. Details in section 3.
3. **State 4 (inside the statements of a body):** the name is read by the expression parser. An
   unknown name as the first word of an operand gives ILLEGAL SYNTAX "name", NOT "not previously
   declared". MEASURED (UNK01). Section 5.
4. **A name that was read as a type once is found the second time.** It is then a type entry
   (kind 03, class 1), not an unknown name. Used as an operand at state 4 it gives NOT PREVIOUSLY
   DECLARED "name". MEASURED (NPD01 line 7, UNK02 line 7, MAC01 lines 18-21). The code that
   gives that message there is not verified (section 6).
5. **An unknown name followed by POINTER gives no message at the name.** It is a forward pointer
   type; the entry stays and the warning DATA TYPE NOT PREVIOUSLY SPECIFIED comes later, from the
   end of the routine. READ; MEASURED (FWD01-FWD06).

## 2. The statement list, `08004620` to `080046C9` (READ)

- `08004662` reads one symbol with `0800BF1A`; `0800466A` is the catcher call if it fails.
- A kind 3 symbol skips the order check (`08004677`). Every other kind, kind 01 included, runs
  the order check `08004C5A` (call `08004684`). For kind 01 the check's table sends it to
  `08004F97`: allowed, state unchanged (`order-check-2026-10-15.md`).
- `08004694` jumps through the table `08009344`. Kinds 01, 03, 0F, 10, 12 go to `0800469A`:
  put the symbol back (`0800C618`), compare the state with 4 (`080046A8`). Equal: call `0800D33C`
  (expression statement). Not equal: call `080063D4` (declaration). Either way an error goes to the
  list's catcher `08004628`, which skips only when the state is above 2 (`recovery-2026-10-15.md`).

## 3. The declaration path for an unknown first word, `080063D4`

### 3.1 The type is read by `08008130` (call at `08006408`)

`08008130` reads a symbol (`08008149`) and picks by kind. Order of the tests: kind 10 at
`0800815E`, kind 1 at `080081EC`, kind F at `08008255`, kind 12 at `0800826E`, kind 3 at
`08008283`; any other kind is ILLEGAL SYNTAX (`08008289`, text `08009D78`).

Kind 1 (`080081F0` to `08008253`), in order:

1. Calls `0800B79A` with 3 and 1 (`080081F0`, `080081F5`): makes a new entry of symbol kind 03
   (type). The 1 is the entry's class (b.68; the same call is made with class 7, 9, 8, C for the
   other type words, `080082B9`, `08008402`, `0800842C`, `08008464`).
2. Moves a name descriptor (`08009D60`, address `08011612`, last index 9: the scanner's 10
   character name buffer) and calls `0800BC70` (`08008218`) with the new entry. From the later
   results this puts the entry in the symbol table under that name (FWD06, UNK02 line 7). The
   body of `0800BC70` was not read: **not verified**.
3. Peeks at the next symbol (`0800C665`, `08008226`). If its kind is 5 (POINTER) it jumps to
   `080082A2` and gives NO message (section 4).
4. Otherwise it gives NOT PREVIOUSLY DECLARED (`0800823A`, descriptor `08009D6C`) through
   `0800500A`, naming the new entry. `0800500A` always raises an error (`recovery-2026-10-15.md`).

The type parser's own catcher `08008138` (`entd`) returns normally with the value `08011464`
(`0800813E`, `ret` at `08008144`). So the error stops inside the type parser and the declaration
goes on, with the type `08011464` (an error marker; its class was not read: **not verified**).
MEASURED: NPD01, TYN13, UNK02, UNK05 - the next message is always the declaration's EXPECTS.

### 3.2 The colon, `08006416` to `0800642C` (READ)

Calls `0800C67E` with kind 33 (`:`). It prints EXPECTS ":" ILLEGAL SYNTAX "<next word>" when the
next word is not a colon, puts that word back and returns without an error. If the colon is
there (TYN13: `xraddr : loc`) it is taken and nothing is printed.

A class B type goes to the routine parser (`08006435`); the error marker does not (**not verified**
that its class is not B, but every probe went on as a data declaration).

### 3.3 The order check for the declaration (`08006454` to `08006464`)

Unless `08008E34` is 4, `4C5A` is called with the kind of the TYPE entry (kind 03). By the order
table the "ordinary declaration" case lets it through at states 1, 2, 3 and moves state 1 to
state 2. Evidence: CMD08, `$KILL nosuch` before MODULE: the unknown name takes this path at state 1,
and the MODULE on the next line is then MISPLACED STATEMENT "MODULE" (the state is 2 now).
The class of `08011464` was not read, so which case of `4CF2` runs is **not verified**; the result
fits the "ordinary declaration" case.

### 3.4 The name, `08006472` to `0800659B` (READ)

Reads the next symbol with `0800BF1A` (`08006472`); its kind goes to b.3C and b.44 (`08006485`,
`08006487`). Then by that kind:

| Kind of the word read as the name | What happens | Evidence |
|---|---|---|
| 1 (another unknown name) | `08006506` falls through to `0800650C`: a new data entry (kind 4) is made with `0800B79A` and entered (`08006539`-`0800656E`), the type is stored in it (`0800655B`), `08006263` checks it. No warning. The name is declared as a data element of the type read before. | UNK02 line 5 (`xx yy`): only NOT PREVIOUSLY DECLARED "XX" and EXPECTS ":" ILLEGAL SYNTAX "YY"; line 6 `yy =: n` is then ILLEGAL DATA TYPE "YY" (a data element of the error-marker type) |
| 4 (a declared data element or routine) | `080064B7` path, not followed to the end. In DCL24 line 8 it gives the warning IDENTIFIER ALREADY SPECIFIED/DECLARED "N" | DCL24 |
| any other kind (a word, an operator, `(`, end of statement, ARRAY, ...) | `08006592`: `0800AE7A` is called, then `08006626` gives the WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED (descriptor `08009A64`, through `080050C9`, which raises no error) naming that word. The word is CONSUMED as the declared name. | NPD01 (`+`, `=:`, END OF STATEMENT), TYN12 (`ARRAY`, `(`), CMD08 |

Then `08006641` and `08006643` move the type entry into the found word's entry at +14H
(`w move b.0x14,r.0x14` with r the name entry). For a word that is only a keyword this is a side
effect. MEASURED in UNK05: after `a1 + a2 =: n` has used `+` and `=:` as declared names, the
`1 + 2 =: n` on the next line gives ILLEGAL DATA TYPE "+" (a normal `1 + 2` gives nothing), while
`n - 1 =: n` after it is silent. The map says +14H of an entry holds the operand type of an
operator version, which fits; the field itself was not read in a second place: **not verified**.

### 3.5 After the name, `08006848` to `08006D9F` (READ)

- For a type that is not an array class: reads the next symbol (`08006848`, put back at
  `080068A9`), and takes `:=` (kind 38, start value `08006B2E`), `?` (kind 32, predeclaration
  `08006BAC`) or nothing.
- `08006D34`: reads one symbol; if it is not a comma (kind 34) it is put back (`08006D6C`) and
  the declaration ends with a normal `ret` (`08006D9F`). A comma is followed by one more name
  (an end of statement after the comma is swallowed, `08006D55`-`08006D68`). So `i + j =: k` is
  three declarations: `i` takes `+`, `j` takes `=:`, `k` takes the end of statement. This is
  exactly NPD01 line 5 and MAC01 line 12.
- The statement list then goes on with the next symbol at the same parse state (still 3), so the
  next unknown name does the same again.

### 3.6 Why the colon-first forms in the task differ

- TYN13 (`xraddr : loc`, first statement of a routine, state 3): type parser kind 1, NOT
  PREVIOUSLY DECLARED; the colon IS there, so no EXPECTS; `loc` is kind 1 and is declared with the
  error-marker type; no more messages. READ + MEASURED.
- NPD01 line 5 and UNK02 line 5: the word after the name is not a colon, so EXPECTS ":" plus the
  consumed word (+ the warning when that word is a found word, none when it is another unknown
  name).

## 4. A name followed by POINTER (FWD01-FWD09, TYN13 does not belong here) - READ + MEASURED

- Kind 1 path, step 3 above: next kind 5 jumps to `08008253` -> `080082A2`. The entry just made
  (kind 03, class 1) is the base. At `080082A2` it is not `08011478`, so it goes to the modifier
  loop (`08008388`): reads POINTER (kind 5), makes a class 8 entry (`0800842C`) whose +18H is the
  base entry (`08008441`).
- No message at the name. The entry stays in the table: FWD06 (`xraddr POINTER : pp`, then
  `INTEGER : xraddr`) gives IDENTIFIER ALREADY SPECIFIED/DECLARED "XRADDR"; FWD09 (`TYPE xraddr =
  INTEGER` later in the module) gives no warning at all (the entry is completed).
- The warning comes from the clean-up at the end of a routine, `08007863`: for each entry of the
  routine's scope of kind 03 and class 8 whose base type (+18H) still has class 1, it gives the
  WARNING DATA TYPE NOT PREVIOUSLY SPECIFIED "<base name>" (`08007A0E`-`08007A33`, descriptor
  `08009CA0`). So FWD05 gives it on line 7, the ENDROUTINE line. For the module level (FWD01,
  FWD02, FWD03, FWD04) the message comes on the ENDMODULE line; that sweep was not read:
  **not verified** in code, MEASURED in the probes.
- FWD05 versus NPD01: the only difference at the start is the word after the name. POINTER (kind
  5, peeked at `08008226`) is the test (`08008234`). Any other word gives the message.
- Only the kind 03 class 8 entry (a pointer) triggers the warning. A bare class 1 entry (NPD01,
  UNK02, UNK04) gives none at the end of the routine. MEASURED.

## 5. The expression path (state 4) - READ + MEASURED

- `0800D33C` reads one symbol (`0800D363`). Kind 4 with class D (a label) is handled there
  (`0800D37A`-`0800D3DB`); everything else is put back (`0800D3DE`) and the expression parser
  `0800E416` runs (`0800D3F4`).
- `0800E45A`/`0800E468`/`0800E46F` read a symbol and jump through the operand-start table
  `0800A55C` (data space, entries are absolute addresses). Entry 01 is `0800F104` (also 00, 05,
  and others): if the compile-time flag `08008E2C` is 0 it gives ILLEGAL SYNTAX (descriptor
  `0800A550`) naming the symbol (`0800F10E`-`0800F119`); inside a `$` expression it is silent and
  takes FALSE. Then the expression catcher `0800E41E` skips to a symbol of kind 18H-2FH, puts it
  back and passes the error on.
- MEASURED (UNK01, state 4): `zz =: n` ILLEGAL SYNTAX "ZZ"; `n + yy =: n` ILLEGAL SYNTAX "YY"
  (the operand after an operator goes the same way, via `0800FE10` / `0800E416`); `vv` alone
  ILLEGAL SYNTAX "VV"; `uu POINTER : pq` ILLEGAL SYNTAX "UU"; `ADDR(tt) =: n` ILLEGAL SYNTAX "TT".
- `n =: ww` gives ILLEGAL OPERAND FOR STORE OPERATOR "WW" (UNK01 line 9): the store operator
  `0800F451` reads its target itself (frontend map, section 3), it does not go through `0800F104`.
- A name AFTER an operand (`n zz =: n`, UNK03): `0800F143` reads the symbol and tests it against
  the list of operator kinds (`0800F158`-`0800F1B0`); kind 01 is not in the list, so the
  expression ends and the symbol is put back (`0800FBE2`). The expression statement `n` is then
  the warning EXPRESSION DOES NOT STORE A VALUE (`0800D45C`), and `zz ...` starts a NEW statement
  and gives ILLEGAL SYNTAX "ZZ". MEASURED (UNK03 lines 7 and 9, in both orders: warning first,
  error second; line 8 `n =: n qq` has only the error). The after-operand table `0800A758` has
  `0800FB98` (NOT PREVIOUSLY DECLARED, descriptor `0800A74C`) for kinds 0 and 1, but its only
  caller is `0800F206`, after the operator list, so kind 1 cannot reach it: READ; it is dead for
  kind 1 as far as `0800F143` is the only way to it (other callers of `0800A758`: none found in
  the disassembly by looking for the address; this is a search result, not an analysis).

## 6. A name that was already read as a type (kind 03, class 1)

- At states 1-3 (declaration, type parser kind 3, `08008283`): it is a normal type. UNK04 line 6
  `aa cc` after `aa bb`: only EXPECTS ":" ILLEGAL SYNTAX "CC" - NO NOT PREVIOUSLY DECLARED for
  `aa`, and `cc` is declared. MEASURED. (`aa` is found, kind 3, so the kind 1 branch is not
  taken.)
- At state 4 as an operand (kind 3 goes to `0800E63B`, then `0800E6FE`: kind 3 or 10 is put back
  and the type parser `08008130` is called at `0800E716`, then `08009377`): NOT PREVIOUSLY
  DECLARED "name" - UNK02 line 7 (`xx =: n`), NPD01 line 7 (`i =: 3`), MAC01 lines 18, 19, 21.
  As a store target it is ILLEGAL OPERAND FOR STORE OPERATOR "name" (NPD01 line 6 `7 =: i`,
  MAC01 line 16).
- **Not verified:** which instruction gives NOT PREVIOUSLY DECLARED here. The type parser alone
  does not (UNK04 line 6 uses the same kind 3 branch and prints nothing), so the message must come
  from `08009377` or from the code after it in `0800E72A`ff.; `08009377` was only seen as a size
  or descriptor routine and not read to its end.

MAC01 lines 18-21, explained with these rules: line 12 (`exmac(INTEGER,2) : i,j`) and line 13
(`: k`) made `i`, `j`, `k` type entries (the cascade there is the declaration rule of section 3.5,
MEASURED lines 12-13). So at state 4 `i + j =: k` (line 18) is NOT PREVIOUSLY DECLARED "I" only: the
catcher skips the rest of the statement. Line 19 `show(k)` is the same for `k`. Line 21 the same
for `i`. Line 17 (`two =: j`) is not an unknown-name case: the macro `two` expands to a line `2`,
so the statement is `2` (warning EXPRESSION DOES NOT STORE A VALUE) and the next statement starts
with `=:` (ILLEGAL SYNTAX "=:"); that is how the output reads. Line 20 (`show(two)`) is the macro
call giving EXPECTS ")" ILLEGAL SYNTAX "END OF STATEMENT" and then ILLEGAL SYNTAX ")"; the macro
text was not traced: **not verified**.

## 7. What each listed probe shows

| Probe | Explained by | Status |
|---|---|---|
| dcl/NPD01 | line 5: section 3 three times (`i`+`+`, `j`+`=:`, `k`+EOS), state stays 3 (INISTACK does not change it). Line 6, 7: section 6 | READ + MEASURED. The statement in the task, "at parse state 4 it gives only NOT PREVIOUSLY DECLARED", holds only for a name that was already read as a type (section 6); a never-seen name at state 4 is ILLEGAL SYNTAX (UNK01) |
| dcl/FWD05 | section 4: POINTER follows; warning from ENDROUTINE `08007863` | READ + MEASURED |
| exp/USE01 | NOT an unknown name. `USING` is symbol kind 56 (a word of the table, statement `08009D5C`); the names after it (`num`, `cnt`) are found names made visible by USING (declared record components), so the reader never makes kind 01. 0 diagnostics | MEASURED. The USING code `08009D5C` was not read for this note: **not verified** how the components are entered |
| dcl/TYN13 | section 3.6: the colon is present | READ + MEASURED |
| dcl/TYN11 | `5 CONVERT xraddr =: n`: after CONVERT the right side is a type read by the type parser (kind 1 branch: NOT PREVIOUSLY DECLARED "XRADDR"); then the warning ILLEGAL DATA-ELEMENT TO BE CONVERTED and ILLEGAL DATA TYPE "CONVERT" come from CONVERT's own code (`0800F9C8`, `0800FA3F`) with the error-marker type. The call from CONVERT to `08008130` was NOT followed | partly explained; **not verified** how CONVERT reaches the type parser |
| dcl/TYN12 | module level, state 2: `xraddr ARRAY : arr(1:3)`. `xraddr`: NPD (next kind is ARRAY (6), not 5). EXPECTS ":" ILLEGAL SYNTAX "ARRAY"; ARRAY is consumed as the name (warning). Then `:` starts a statement: kind 33 is ILLEGAL SYNTAX (table `08009344`). Then `arr`: section 3 again, with `(` consumed (EXPECTS ":" ILLEGAL SYNTAX "(" + warning). Then `1` refused (MISPLACED STATEMENT "") and parsed as an expression (`1:3`: warning EXPRESSION DOES NOT STORE A VALUE), then `)` ILLEGAL SYNTAX ")" | READ + MEASURED, all ten lines accounted for |
| dcl/DCL24 | line 5 `LABEL : lab` at state 2: the order check refuses the LABEL (MISPLACED STATEMENT "LABEL"), the declaration's catcher skips the statement, so `lab` is never declared. Line 8 `lab : n + 1 =: n` is the first statement of the body (state 3): `lab` is unknown -> NPD "LAB"; the colon is there; the name `n` is declared (kind 4) -> warning ALREADY SPECIFIED/DECLARED "N"; `+ 1 =: n` is the next statement: ILLEGAL DATA TYPE "+" (a prefix `+`). Line 9: `lab` is now a type entry, so `GO lab` gives ILLEGAL SYNTAX "LAB" (GO expects a label). The rest of lines 9, 10 (the IF cascade, OUTPUT) was not traced | lines 5 and 8 READ + MEASURED; lines 9, 10 **not verified** |
| dcl/DCL64 | `TYPE en = ENUMERATION (x3, zz)`: `ENUMERATION` is not an unknown name (no NPD for it), `x3` is a declared integer, and the last message ILLEGAL SYNTAX "ZZ" is not the unknown-name rule (that would be NPD "ZZ" at state 2). The enumeration list code is not read (frontend map: "not read") | **cannot be explained from the code read**; not an unknown-name start |
| pre/CMD08 | `$KILL nosuch` (before MODULE, state 1): the command leaves the word; the statement list reads it as kind 01 at state 1 -> declaration: NPD "NOSUCH", EXPECTS ":" ILLEGAL SYNTAX "END OF STATEMENT", warning ALREADY SPECIFIED/DECLARED "END OF STATEMENT" (the end of statement is consumed as the name). The order check inside the declaration moves state 1 to 2, so `MODULE` on the next line is MISPLACED STATEMENT "MODULE" | READ (sections 3.3, 3.4) + MEASURED. That the `$KILL` handler leaves the word unread was not read: **not verified** |
| pre/MAC01 lines 18-21 | section 6 | explained, with the macro text of lines 19-20 **not verified** |

## 8. The new probes (real compiler, lane 1)

All use `PROGRAM : main` + `INISTACK stack` or a routine; messages as printed in the `.diag`.

- `tests/oracle/dcl/UNK01.PLNC` - unknown names at state 4 (after `1 =: n`): start `zz =: n`,
  operand `n + yy =: n`, store target `n =: ww`, alone `vv`, before POINTER `uu POINTER : pq`,
  inside a call `ADDR(tt) =: n`. Result: ILLEGAL SYNTAX for zz, yy, vv, uu, tt; ILLEGAL OPERAND FOR
  STORE OPERATOR "WW". 15 lines, 6 diagnostics.
- `tests/oracle/dcl/UNK02.PLNC` - routine `r2`, first statement `xx yy` (two unknown names), then
  `yy =: n` and `xx =: n`. Result: NPD "XX"; EXPECTS ":" ILLEGAL SYNTAX "YY" (no warning); ILLEGAL
  DATA TYPE "YY" on line 6; NPD "XX" on line 7.
- `tests/oracle/dcl/UNK03.PLNC` - a name after an operand at state 4: `n zz =: n`, `n =: n qq`,
  `(n + 1) kk =: n`. Result: warning EXPRESSION DOES NOT STORE A VALUE then ILLEGAL SYNTAX for the
  word, except line 8 (a store) which has only the error.
- `tests/oracle/dcl/UNK04.PLNC` - routine `r4`: `aa bb`, then `aa cc`, then `INTEGER : dd`, `1 =: dd`.
  Result: NPD "AA" and EXPECTS ":" ILLEGAL SYNTAX "BB" on line 5; only EXPECTS ":" ILLEGAL SYNTAX "CC"
  on line 6; nothing after.
- `tests/oracle/dcl/UNK05.PLNC` - routine `r5`: `a1 + a2 =: n`, then `1 + 2 =: n`, then `n - 1 =: n`.
  Result: the NPD cascade of line 5 plus the warning EXPRESSION DOES NOT STORE A VALUE; line 6 gives
  ILLEGAL DATA TYPE "+"; line 7 nothing.

## 9. What `src/fe/parse.c` has against this (read only, nothing changed)

`unknown_type_statement` (`src/fe/parse.c`, near line 4262) and its caller in `parse_module_items`:

- It is called only when the name is alone on the line or is followed by an end of statement, a
  keyword or a comma. The real rule (sections 2, 3) is by parse state only: every unknown first
  word at state 1-3 takes the declaration path, whatever follows (UNK02: another unknown name;
  TYN13: a colon; TYN12: `ARRAY`; DCL24 line 8: a colon).
- It always prints EXPECTS ":" and the warning. The real compiler prints neither when the colon
  is there (TYN13), and prints no warning when the word after the missing colon is another unknown
  name (UNK02), because that word becomes a new data element.
- It makes no entry for the name. The real compiler enters a type (kind 03, class 1) at once, which
  is what the second use sees (NPD01 lines 6, 7; UNK02 lines 6, 7; UNK04 line 6; FWD06).
- A name followed by POINTER is a different path (section 4).
- Inside a routine body at state 4 the real compiler gives ILLEGAL SYNTAX "name" (UNK01), not NPD.
- The word consumed as the declared name changes that word's entry (section 3.4; UNK05).
