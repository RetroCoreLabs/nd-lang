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

## 0800A1BA, 0800AA14, 0800ACB0 (looked at 2026-12-13, not read through)

- `0800A1BA` is 760 lines long and has four callers (`0800E8B0`, `0800F3E3`, `0800F572`, `08010846`). It
  raises ILLEGAL DATA TYPE three times through `0800500A` (descriptors `0800A0FC`, `0800A108`: the node's
  name; `0800A114`: code 0). It calls `0800AA14` once and `0800ACB0` twice. Its first part (byte +30 of
  the operator entry = 3FH, `0800A1C7`) walks the operand list (next at +0EH) and puts a new node made by
  `0800B79A` (arguments 3 and 8; bit 19H of +8 set; then `0800C884`) in front of operands of class 9 or 0AH, or class 5
  with +24 above 6.
- `0800AA14` (221 lines, one caller `0800A355`) raises ILLEGAL DATA TYPE three times (descriptors
  `0800A120`, `0800A12C`, `0800A138`, each with the node's name). `0800ACB0` (119 lines) raises no message
  and calls itself.
- All six descriptors point at the same text, ILLEGAL DATA TYPE (`08009040`, length 10H). Which operand
  shapes reach each of the six sites was not read, and no probe was made for them.

## 0800E41E - the general expression catcher (read 2026-12-13)

The catcher of the expression reader `0800E416` (`entd` at `0800E41E`) keeps the symbol kind in b.3CH. While
the kind is below 18H or above 2FH (`0800E424`-`0800E42D`) it reads the next symbol (`0800BF1A`). At a
symbol of kind 18H to 2FH it puts it back (`0800C618`), clears `08008F44` (the result node of the
expression), calls `08014227` (which clears `0800B6B8` only) and passes the error up (`retk`, `0800E455`).
This is what ours does already (`expression_catcher_skip`, `stops_catcher` in `parse.c`, where the kinds are
listed). What `0800B6B8` holds was not read. Nothing new is built.

"," as an operator was not read in this round: the "," entry is `08011484` (pointer to `08013C74`), written by
the word reader at `0800C111` and by `08008D92`; how the expression reader uses it was not read.
