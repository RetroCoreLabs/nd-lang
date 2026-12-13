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
