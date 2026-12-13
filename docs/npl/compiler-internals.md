# NPL-1896D - what the compiler binary shows

Read in Ghidra on 2026-10-12 (program `NPL-1896D.BPUN`, language `ND-100:BE:16`, image base 0,
31 144 words). Addresses are hexadecimal word addresses as Ghidra prints them (`ram:593c`);
the hexdump tool shows BYTE offsets, twice the word address. Every statement below names how
it was verified: **bytes** (decoded from the words by hand or by the listing), **run** (seen in
the real compiler's output of the same day, `plan.md` section 2), or **reading** (follows from
the code read, not yet seen in a run). The Ghidra project holds the same findings as bookmarks
(category `npl`), names and comments.

## 1. Entry, data field, calling convention

- Word 0 is `JMP I *+2`, word 1 `JMP I *+2`: start through word 2 = `58F6`, restart through
  word 3 = `5902` (the PD sheet's start 0 / restart 1). **bytes**
- `NPL_START` (58F8): `LDA *5910` (= 5856) `COPY SA DB` - B is set to `5856` and never changes;
  then a call through `5911` (= 59F7, `INIT_STATE`), `LDA *5912` (= 58EB, the banner text)
  and a call through B+4 (`PRINT_TEXT`), two calls of B-0x17 (new line on the terminal), then
  the main loop through `5913` (= 5AB7). **bytes, run** (the banner is printed first).
- Banner at 58EB: `NORD PL NOVEMBER 1979'`. **run**
- **The routine vector**: 52 pointer words from `5836` to `5869`; B = `5856` is in its middle,
  so every call in the compiler is `JPL I n,B` with n from -0x20 to +0x13. Decoded list:
  index 0:5A11 1:5933 2:5937 3:5935 4:5939 5:593B 6:5EE8 7:6CC6 8:6CD2 9:59AA 10:6135 11:6199
  12:619B 13:6510 14:65E0 15:65E1 16:64BC 17:64D3 18:669B 19:669C 20:681F 21:6846 22:6870
  23:6882 24:68AD 25:68C7 26:6917 27:6B06 28:6CB6 29:6CFF 30:6D0C 31:6D12 32:6D21 33:6D37
  34:6D48 35:6D4E 36:6D58 37:6D65 38:6D84 39:6D7B 40:6DC3 41:6D8F 42:6D91 43:6DA7 44:6D8D
  45:6DA9 46:6DCC 47:6DDC 48:6DEA 49:6DED 50:7744 51:77EB. B+n is index 32+n. **bytes**
- **Prologue and epilogue**: every routine begins `COPY SL DD; JPL I -2,B` (6D0C,
  `ENTER_SAVE_LINK`: pushes the link on a stack at B-0x2A) and ends `JMP I -1,B` (6D12,
  `LEAVE_RETURN`). So the compiler's routines are reentrant through a link stack, the method
  the manual's section 5.2 shows for recursive NPL subroutines. **bytes**
- Variables of the compiler are B-relative words below B: B-0x68/-0x67 the name of the last
  label (two words), B-0x6A lines since that label, B-0x69 the current element (pointer to its
  symbol entry), B-0x6E/-0x6F/-0x70 the device numbers (list, output, communication), B-0x5C
  the length of the element buffer at 55EC (B-0x5D is the read index into it; the lexer at 5D44
  fills it with one element: 5E7F moves the write index to B-0x5C and clears B-0x5D), B-0x64 the
  current statement handler (`JMP I -0x64,B` ends a statement).
  **reading**

## 2. Output primitives (verified by reading, the names in Ghidra)

| vector | address | what it does |
|---|---|---|
| B+6 | 6D84 `OUT_CHAR` | one character from A to the current output device |
| B+4 | 6D58 `PRINT_TEXT` | text at the address in A, byte by byte through B+0xB (`GET_BYTE`), until a `'` (0x27): so every text in the binary ends with a quote, and the quote is not printed |
| B+5 | 6D65 `PRINT_NUMBER` | the number in A in decimal (`AAA 0x30` per digit) |
| B+7 | 6D7B | the two characters packed in A |
| B-0x18 | 6CD2 `OUT_CRLF` | `SAA 0xD`, `SAA 0xA` through B-3, then resets the column at B+0x60 |
| B-0x17 | 59AA | swaps the output device (B-0x6F) with the communication device (B-0x6E), calls `OUT_CRLF`, swaps back: a new line on the terminal |
| B+2 | 6D48 `PRINT_EQSTAR_CRLF` | prints the word `=*` (literal at 6D57) through B+7, then `OUT_CRLF`: the writer of `NAME=*` lines (run: `SU1=*`, `VAR=*;0` begins the same way) |
| B-0x19 | 6CC6 | clears 64 words at 0x3C,X: the line buffer |

## 3. The error reporter (593C, `ERROR_REPORT`)

Five entries select the piece after `ERROR`: 5933 (A=0, `, `), 5935 (A=1, ` IN `), 5937 (A=2,
`, ILL. `), 5939 (A=3, `, TABLE `), 593B (A=4, ` IN COMPILER `); the pieces are the texts at
5919, 591B, 591E, 5922, 5927, reached through the table at 592E. They sit in the vector at
B-0x1F, B-0x1D, B-0x1E, B-0x1C, B-0x1B. **bytes**

The caller writes the subject text right behind its call: at 5B19 the main loop has
`JPL I -0x1E,B` followed by `'STATEMENT''` - that is `ERROR, ILL. STATEMENT`. **bytes, run**

What the reporter does, in order (**bytes**; the run confirms the shape):

1. saves A at B+0x28 and L (= the address of the subject text) at B+0x29;
2. if the label name at B-0x68 is not empty: prints the name (B+1), `+`, and the line count
   B-0x6A; else prints the line count alone (run: `2 ERROR, ...` and `SU1+0 ERROR, ...`);
3. when the list device is in use (B-0x6E not equal to B-0x70): 32 blanks, else 5 asterisks
   (5963..596C) - the manual's "preceded by some asterisks" on the list device;
4. ` ERROR` (text 5915), the piece, the subject text through `PRINT_TEXT`;
5. for the kinds that name an element (the jump table at 5975): `  -`, the element's name from
   its symbol entry (two words at offset 1 of the entry at B-0x69, printed through B+1), `-`
   (run: `  -VAR-`);
6. two new lines, then the recovery (5990..599B): B-0x6B (the "reporting" flag set at 5945) is
   cleared; if the element buffer holds an element (B-0x5C not zero) elements are read through
   B-0xE (669B) until one with the code 0x3A, which is the `;` of the table at 5E8A (word `103A`;
   a line end is a `;` too unless `@ICR`), that is to the end of the statement in the buffer; if
   the buffer is empty the lexer state is reset (5A11), one element is read (5D44) and the state
   reset again; then `JMP I *59BC` = 5AB7, the statement loop. The reporter never returns to its
   caller. (Decoded 2026-10-14; the earlier reading "error count" and "up to a colon" was wrong.)

Texts of the subjects found: `STATEMENT` (5B1A), `DOUBLE DEFINED` (140A), `DOUBLE DEF` (63D7),
`DECL` (6467, 650F), `NO )` (64D3), `DATA EXPR ` (65B6), `ELEM` (666E), `ELSE/FI/OD` (6895),
`WHILE` (68AA), `TOO COMPLEX` (68DE), `RELATION` (69DE), `COMMAND` (5C4A),
`OD (IMPROPER IF-FI/DO-OD NESTING)` (610F), `MISSING CONTROL TERMINATION` (1212),
`TOO DEEP MODULE NESTING` (1498), `ILL. ENDMODULE`, `IMPORTED NOT EXPORTED`,
`NOT EXPORTABLE`, `EXPORTED NOT DECLARED`, `NOT DEFINED` (16E4..1710), and a
`WARNING: SUBROUTINE E...` text at 59BD. End texts at 5C4A: `)LINE'`, `- END OF COMPILATION'`,
` ERRORS DETECTED'`.

## 4. The main loop (5AB7, `MAIN_LOOP`)

`MAIN_LOOP` clears the statement state (B-0x24, B-0x69, B-0x30), calls B-0x12 (65E0, the
element reader: the first thing every statement does), then B+0xE, and dispatches with
`RADD SA DP` on the class of the element into seven cases (5AC0..5AC6). The table at
5A32..5A56 holds the handlers of the statement words (6378 637A 637C 646A 64B2 62BB 62D7 62DD
6321 632E 6350 6130 6120 5FA5 6034 604C 5FA7 6065 6062 60D2 6186 6183, ending with 5AB7 =
the loop itself), indexed by the reserved word's number. A declaration reaches 5AEC..5B0D
(`SAA 7; MPY -0x62,B`: seven words per declared item). **reading**

## 5. The symbol table and the reserved words (**bytes**, decoded by a script)

The manual says "5 locations per symbol". Measured: an entry is five words - name (two words),
code, flags, value - and the name is packed as up to five characters of six bits each (the
low six bits of the ASCII code, `char AND 0x3F`, so `A` = 1, `Z` = 26, `0` = 48, `9` = 57),
the first character in the highest bits, right-aligned in the 30 bits. This is the whole
"first 5 characters are significant" rule in hardware form: a sixth character has no room.
The element reader packs a name this way at 66CF..66D5 (`BSET ZRO 0x6 DA` keeps six bits,
`SAD 6; RADD` shifts the double word at B-0x3C left by six and adds the character).

The predefined table lies at 5384..5527 and is entered into a hash table at start (`INIT_STATE`
calls 6731 through the pointer at 5A1F: 64 chain heads at 552C, chains at 556C, each
predefined entry inserted through 675E). Decoded (code in hex):

| words | flags | entries (name=code) |
|---|---|---|
| 5384..540F | B000 | MAC command words: 9DBUG MCDEF LSTM 9S 9R 9IRT 9ORT BP BT BX BA BD BL BSTS BB BMPR BIR 9TSS 9XX 9E 9LTP FIX CLOAD GJEM HENT SAM SYSDF BPUND (all code 0) |
| 5410..545A | 6200, 6400 (AD), 6600 (TAD) | registers: A=0D X=0E T=0F B=10 L=11 D=12 P=13 AD=15 TAD=16 K=17 Z=18 Q=19 O=1A C=1B M=1C |
| 545B..54F0 | 8000 | DOUBL=1E INTEG=1D REAL=00 TRIPL=1F ARRAY=20 POINT=21 SYMBO=22 DATA=23 BASE=24 ESAB=25 DISP=26 PSID=27 SUBR=28 RBUS=29 GO=2A CALL=2B IF=2C THEN=2D ELSE=2E FI=2F WHILE=30 AND=31 OR=32 FOR=33 STEP=34 TO=35 DO=36 OD=37 EXIT=38 EXITA=39 |
| 54F1 | C000 | FAR=43 |
| 54F6..5527 | 7000 | XOR=4D BONE=50 BZERO=51 SHZ=52 SH=53 SHR=54 SHL=55 GOSW=56 BIT=63 NBIT=64 |

Things this settles or opens:

- The reserved words are exactly the manual's list (Appendix A.2) - with the five-character
  cut applied (`INTEG`, `DOUBL`, `TRIPL`, `POINT`, `SYMBO`), so `INTEGERS` or `POINTERX` are
  the same words. MIN IS in the table, as `,MIN` at 5528 with code 4F (found in the third
  round; the first decode stopped one entry short).
- `REAL` has code 0 where the others count up: its handling is special (the manual: REAL is
  TRIPLE or DOUBLE by the floating format) - a probe for `REAL` declarations.
- No MODULE, IMPORT, EXPORT, ENDMODULE words are in the table although their messages exist:
  they are either recognised elsewhere (the `@` command path) or dead text. A probe with
  `MODULE X` as a statement and as `@MODULE` decides it.
- The `@` command names (DEV, EOF, ICR, CR, OCT, DEC, CLEAR, MODE, XREF, FLO32, FLO48, MAC,
  LIB, ELIB, STLIB, NSLIB) are NOT in this table: the command reader keeps its own list,
  still to be found (start from the main loop's class dispatch, case for `@`).
- The MAC command words of the first block (`)9DBUG`, `)MCDEF`, `)BPUND`, `)CLOAD` and the
  rest) are MACM / FMAC commands: the compiler knows them, most likely to pass or to refuse
  them in `@MAC` mode - a probe.
- **The dumped image holds the hash table already built**: the chain heads at 552C point into
  the 5384 table (e.g. head 542D is the word in front of the `P` entry), so an entry is
  [link][name hi][name lo][code][flags] with the link in front, and the words the decoder
  printed as "value" are the links of the following entries. The decode of names and codes
  is unaffected.
- **Three entries carry a leading comma (0x2C) in the name: `,IF` (54AB), `,SHR` (550F)
  and `,MIN` (5528, code 4F).** Measured on the real compiler (R2 in `language.md`): `IF`,
  `SHR` and `MIN` compile and write the right MAC text, so these entries are reached. The
  comma is the compiler's private name space: its generated labels are `,0001`, `,0002`
  (seen in the output and in `)KILL ,0001`). IF, SHR and MIN are also MAC's own built-in
  symbols (`SKP IF`, `SHR`, `MIN`) - a reason to keep them apart from user names in the table -
  but HOW the plain word reaches the comma entry is not read yet: LOOKUP (6760) compares both
  name words exactly (6772..6777), and the hash takes six bits of the low word (6766..676E),
  which is the same bucket for `IF` and `,IF`. Read the reader's first-character path
  (66A3..66BC: the first character is kept in B-0x3A and dispatched for the range 0x35..0x3D)
  before copying the table: the plain word may get the comma added there. Our compiler does not
  need the comma: it needs the words and the codes.
- **A program's name that is a MAC word** (measured 2026-10-17, probes MW01..MW21, units J01 J21
  J22): a name whose five-character form is one of the 207 entries of the MAC word table
  (5005..5410, `src/npl/compiler/macwords.inc`) is held as a comma and its first four characters, so it stays
  five characters: `IOF` is `,IOF`, `MCDEF` and `MCDEFX` are `,MCDE`, `PRINT` is `,PRIN`. This holds
  in declarations, operands, labels, `GO FAR`, `)KILL`, the SUBR name of an error line
  (`4 IN ,MCDE`) and the element of a message (`-,MCDE-`). A name of four characters that is not in
  the table (`MCDE`) is left as it is. A SUBR name that is such a word also gives a warning, once per
  name of the SUBR list, when the SUBR line is read (NPL025): on the console
  ` WARNING: SUBROUTINE ENTRYPOINT CHANGED TO ,MCDE`, with a blank in front and an empty line after
  it and never an empty line before it; in the listing `***** WARNING: ...` after the SUBR line with
  one line end in front, also after another message; not counted in ERRORS DETECTED. A SUBR refused
  with ILL. STATEMENT gives no warning (MW21). Where in the binary the comma is added is not read yet
  (section 6).

## 5b. How the real compiler parses (**bytes**, read 2026-10-12, second session)

This is the model the Linux compiler should copy, because it is what makes the messages and
the text come out the same.

**One element at a time.** The element reader (65E0, vector B-0x12) is called at the start of
every statement and by every statement handler for the next element. It calls the character
classifier (669B, vector B-0xE), which fetches characters through B+0xD and sorts them by a
class table (the compares at 66AA..66BB), skips blanks and comments, and for a letter or digit
packs up to five characters into the two words at B-0x3C (66C9..66D5: `BSET ZRO 6` keeps the
six low bits, `SAD 6; RADD ST DD` shifts them in) and then calls LOOKUP (6760). The result of
the reader is the element CLASS in B-0x38 (the main loop dispatches on it with `RADD SA DP`
at 5ABF: seven cases) and the symbol entry in B-0x30 (also kept in B-0x69 for the `-NAME-` of
a message). Element classes have four-character listing names in a table at about 4E80
(descending codes: STRI=40 REF=3F COLO=3E FCON=3D DCON=3C ICON=3B STAN=3A, then the reserved
words 39..1D and the registers 1C..0D); so the classes beyond the reserved words are: string,
reference (the `"..."` form), colon, floating constant, double constant, integer constant,
and STAN (likely "standard", the element is a plain name).

**LOOKUP (6760).** Hash from the LOW name word (6766..676E: shifts of the double word, six bits
kept, `ADD *6790` = the chain-head table at 552C), walk the chain (word 0 of an entry links,
words 1 and 2 are the name), compare the low word (6772) and then the high word (6775..6777)
exactly, and if nothing is found make a new entry (677A..6787: link in, name, flags from
6793) - so an undefined name becomes a symbol at first sight, with the "undefined" flags,
which is how a forward CALL or GO works and why the manual's "Error, undefined" comes only at
RBUS for locals. The predefined words are entered the same way at start (6731).

**Statements.** The main loop (5AB7) clears B-0x24, B-0x69, B-0x30, reads an element, and
dispatches on its class. A reserved word goes to its handler through the table 5A32..5A56
(one address per word code; 5AB7 itself for words that only end something). A control word
is checked against the nesting stack: seven words per level, the level count at B-0x62, the
entry read at 5AEC..5AF2 (`SAA 7; MPY -0x62,B; ADD 0x2B,B`), and a kind value of 8 or more
means the word is not allowed here (`ERROR, ILL. STATEMENT` at 5B19). A statement handler ends
with `JMP I -0x64,B`, the handler address kept for the "continue this statement" case.

**Expressions.** The operation parser keeps a two-word backtracking stack at B-0x28 with its
pointer at B-0x27 (6676..6694 push a pair and compare the top pairs); when it is full the
message is `TOO COMPLEX` (68DE). This is the "no priority, left to right" rule in code: each
operation is written as soon as its two operands are known, and the stack only holds what a
quoted expression or an index needs.

**Element ring and look-ahead.** The reader works on a ring of 24 records of seven words
(base in the word at 68E4, index B-0x2F, pushed-back count B-0x2E): 68AD (vector B-0x8)
saves the current element (its symbol entry and the character position) in the next record
and reads the next element; 68C7 (vector B-0x7) steps back one record. So a statement handler
may read ahead and give elements back - the manual's "backtracking stack" for expressions is
this ring plus the pair stack above; stepping back with nothing to give back raises
`TOO COMPLEX` (68DD, text at 68DE).

**Symbol entry layout** (681F, the "define" step): word 0 link, words 1-2 the packed name,
word 3 the reserved-word code or the symbol's value (for a constant element, class 3B, 3 or
4, the value from B-0x39), word 4 the flags built from the element attributes: the class
shifted left 3, then three attribute words (B-0x37, -0x36, -0x35) each shifted in by 3, and
bits 0-2 for three one-word switches (B-0x33, -0x32, -0x31). The main-loop class values:
0/1 a name or constant starts an expression statement (handler 615D), 2 a reserved word that
is not a statement word (code up to 0x56), 3 a statement word (code 1D..3A, handler from the
table 5A39: INTEG 6378, DOUBL 637A, TRIPL 637C, SYMBO 646A, DATA 64B2, BASE 62BB, ESAB 62D7,
DISP 62DD, PSID 6321, SUBR 632E, RBUS 6350, GO 6130, CALL 6120, IF 5FA5, ELSE 6034, FI 604C,
WHILE 5FA7, FOR 6065, DO 6062, OD 60D2, EXIT 6186, EXITA 6183; ARRAY, POINT, THEN, AND, OR,
STEP, TO have none and give `ILL. STATEMENT` at the start of a statement), 5 a line that is
copied out whole (5B12: the `*` line, through B-0x7 and B-0x12, then CRLF).

**Declarations** (6378 for INTEGER, 637A DOUBLE, 637C TRIPLE, all into 637D). The handler
keeps the type in B+0x47, the kind in B+0x48 (3 = variable, 4 after `ARRAY`), the size in
words in B+0x49 (1, 2, 3), a flag in B+0x4A after `POINTER`, reads the name, defines the
symbol (681F through B-0xC), and writes the text: through B+7 the two characters of the
literal at 6435 (`=*`), then for every word of the size the literal at 6436 (`;0`) in a
`JNC` loop over X, then CRLF (63DD..63EF). So `INTEGER V` is `V=*;0`, a DOUBLE `V=*;0;0`
and a TRIPLE `V=*;0;0;0` - the manual's `V,0` form is not what this version writes. A value
(`:=`) and the other forms branch off at 63D1 by a table (6434): still to read.

**SUBR and RBUS** (632E, 6350). SUBR sets B-0x34 (inside a subroutine) and B-0x42, reads
the entry names in a loop (633C..6342: define each, save the name at B-0x66 for the error
line's `IN S1`), until the element is not a comma (class 0x42) or a colon follows. RBUS
clears B-0x34, prints the text at 6364 (`)FILL`) and CRLF, then walks the local symbols
(635A, through B-0x9) and prints `)KILL name` for each - one line per name, generated
labels included - until B-0x3F is 0.

**Generated labels.** `,0001`, `,0002`, ...: a comma and four decimal digits (seen in R2),
killed at RBUS like other locals. The counter's place and whether it restarts per
subroutine are probes (two IFs in one SUBR, then one in the next).

**Output.** All text goes through OUT_CHAR with a column counter at B+0x60; the object device
and the list device are B-0x6F and B-0x6E, and the `@DEV` form `1,1,1` makes both the
terminal, which is why the run showed source and object text mixed.

## 5c. The `@` commands and the lexer state machine (**bytes**, third session)

**Command table** at 5A86..5AB5, three words per entry (handler address, then the name
packed the same six-bit way), ended by FFFF:

| handler | name | handler | name |
|---|---|---|---|
| 5B9E | ICR | 5B29 | LIB |
| 5BA1 | CR | 5B79 | ELIB |
| 5C66 | EOF | 5B6D | STLIB |
| 5BA3 | `,OCT` | 5B6F | NSLIB |
| 5BA5 | `,DEC` | 5D1C | XREF |
| 5BA8 | MAC | 5A24 | FLO48 (sets the code of REAL to 1F = TRIPLE) |
| 5BAB | DEV | 5A2C | FLO32 (sets it to 1E = DOUBLE) |
| 5C2F | MODE | 5C47 | `,CLEA` (CLEAR, cut to five) |

So the command set is exactly the manual's list (section 7.1 and 7.2), no `@IF`, no `@REF`,
no `@MODULE`. `@FLO48`/`@FLO32` explain why REAL has code 0 in the table: `INIT_STATE`
(5A05..5A10) tests the floating hardware (`NLZ`) and calls one of the two to patch the REAL
entry's code (the `STA I *5A29` into 5467).

**The comma, explained by the company it keeps.** The words with a leading comma in the two
tables are OCT, DEC, CLEAR, IF, SHR and MIN - and every one of them is a MAC command or
built-in symbol (`)OCT`, `)DEC`, `)CLEAR`, `SKP IF`, `SHR`, `MIN`). The compiler is written
in NPL and assembled by MAC; a packed-name table written in its source could not spell those
words bare without MAC reading them as its own symbols, so they were written `,IF` and so on.
How the runtime lookup still matches the bare word is in the lexer below (not finished).

**The lexer** is decoded in section 5h (the earlier reading here had the tables mixed up: 5E8A is the
character table, 5EA3 the name and number automaton).

The legality table of the nesting check is at 5A5F..5A85: pairs of (kind, state) values
0..0xD, read by 5AEC..5AF2.

## 5d. The emitter table (**bytes**, 6A28..6B03) and the operator codes

The mnemonic table is a list of groups, each ended by FFFF, each entry one word of key and
two words of text (four characters, a trailing blank where the mnemonic is three):

| group | key = (register, operator) | entries |
|---|---|---|
| memory reference | high byte: 00 A, 04 T, 02 X, 0E none, 10 AD, 13 TAD; low byte: the operator code (bit 7 set for the AD forms) | `LDA LDT LDX STZ STA STT STX MIN ADD SUB AND ORA MPY JMP JPL JAP JAN JAZ JAF JXN JXZ JNC LDD FAD FSB FMU FDV STD LDF STF FAD FSB FMU FDV` |
| bit set | 63 `ONE`, 64 `ZRO` (BIT, NBIT), 65 `ONE`, 66 `ZRO`, 50 `ONE`, 51 `ZRO` (BONE, BZERO) | written as `BSET ONE n0 DA` / `BSKP` |
| one-bit registers | the text `K Z Q O C M '` | for `BSKP ONE SSK` and friends |
| relations | 5A `GRE`, 5B `EQL`, 5C `UEQ`, 5E `LST`, 60 `MGRE`, 62 `MLST` | the `SKP IF` conditions |
| shift registers | 0D `SHA`, 0F `SHT`, 12 `SHD`, 15 `SAD` (the register codes of A, T, D, AD) | |
| shift types | 52 `ZIN`, 53 blank, 54 `ROT`, 55 `LIN` (SHZ, SH, SHR, SHL) | |
| register operations | 44 `COPY`, 45 `COPY`, 46 `SWAP`, 47 `RADD`, 48 `RSUB`, 4B `RAND`, 4C `RORA`, 4D `REXO` | |
| register-operation modifiers | 01 `AD1`, 02 `ADC`, 03 `CM1`, 04 `CM2` | |
| literal texts | `BSET BCM 170 DT'`, `BSET` | |

So the **operator codes** of the language, read off this table and the symbol table together:
`:=` 44, `=:` 45, `:=:` 46, `+` 47, `-` 48, `*` 49, `/` 4A, `/\` 4B, `\/` 4C, XOR 4D,
MIN 4F, BONE 50, BZERO 51, SHZ 52, SH 53, SHR 54, SHL 55, GOSW 56, the relations 5A..62
(`>` GRE, `=` EQL, `><` UEQ, `<` LST, and the absolute forms MGRE, MLST; `>=` and `<=` are
the negations, 5D and 5F by the gaps), BIT 63, NBIT 64, and the jumps GO 67, CALL 68 (the
`JMP`/`JPL` entries carry 67/68). The register codes are the symbol table's: A 0D, X 0E,
T 0F, B 10, L 11, D 12, P 13, AD 15, TAD 16, K 17 ... M 1C.

**The expression engine** (6199, vector B-0x15; 619B, vector B-0x14, is the entry that
takes the primary register in A): sets the primary register to A (`SAA 0xD` at 6199),
clears its state (B+0x42, B+0x41, B-0x46), calls B-0x4 (6B06, which starts the output line),
reads an element and dispatches on its class through the table at 61AD (`RADD SA DP` at
61AC). This is the heart of the emitter and the next thing to read: each case writes one
instruction through the table above with the current primary register and the operator.

## 5e. The expression automaton and the line writer (**bytes**, fourth round)

**Expression automaton** (61B4..629A). After the primary register is set, every element of
the statement is sorted into one of seven operand classes (B+0x43: 61B4..61C9 - a constant
that is a plain number, a quoted thing, a register, a name, a period, an operator, the end)
and the pair (state at B+0x41, class) indexes the table at 629F, four states of seven words:

```
state 0: 200F 2000 101B 200F 201E 002A 003B     expecting the first operand
state 1: 00B8 00B8 00B8 00B8 2027 002A 003B     after an operand: an operator or the end
state 2: 10B6 303D 107B 1049 1062 1071 0075     after an operator: the second operand
state 3: 10A3 30A8 00B8 00B8 00B8 00B8 00B8     inside a period chain
```

Top four bits = next state, low twelve = action offset from 61E2; 0B8 is the error exit
(629A, `ERROR IN` with the subject). Read so far: offset 00F (61F1) takes a register element
as the primary register and sets the operator to `:=` (44); 000 (61E2) handles the period
chain (reads elements while the class is 0x57, the period, and loads them into X); 01B
(61FD) takes a register as the new primary. The rest of the actions (6200..6298) write one
instruction each through the line writer and are the next reading.

**Line writer** (6B06, vector B-0x4; the manual's "every operation becomes one instruction"
in code). It takes the operator (B-0x47), the primary register (B-0x48), the element class
(B-0x38), its attribute (B-0x37: global, local, base, disp), the size (B-0x35: 1, 2, 3 words)
and the value (B-0x39), and fills a fixed-field record at B-0x2D that is then printed:

- word 0: the mnemonic, looked up with the key ((register - 0x0D) * 4 + attribute - 1) * 128 +
  operator through B+0x11 (6BE1..6BEB) - that is the (register, operator) table of 5d;
- a form table (the word at 6C0B, indexed by (size - 1) * k + mode) gives bits that switch
  fields on: bit 0 a text at 6C0C into word 4, bit 1 (6C0D) into word 3, bit 2 (6C0E) into
  word 2, bit 3 (6C09) into word 6, bit 4 a `-NAME` suffix (6BD9..6BE0 print `-`, then the
  base field's name): these are the `(`, ` I`, `,X`, `,B` and `-BA` parts of `LDA I (K`,
  `LDA K,B`, `LDA K-BA,B`, `LDA I (ARR,X`;
- a constant operand within -128..127 (6B3E..6B43) is written as the argument instruction:
  the text `SA` or `AA` (6B81: `SAAA`), the register letter from a table at 6B83 (`A`, `X`,
  `T` ... by register code), a blank, then the number through `PRINT_NUMBER`; the operator
  `-` (48) negates the constant first (6B3A..6B3D), so `A-5` is `AAA -5`; outside the range
  the literal form is used (6B89, `(n`).
- word 6 also takes `=` forms for the DISP/BASE definitions (6B8B..6B93 choose 6C08 or
  6C09 by whether the value is 0x3D `=`).

**The line record is the line itself.** B-0x2D holds the address 562C (the word at 5829),
a 64-word image of one output line that 6CC6 (vector B-0x19) clears before each statement;
the writer stores two-character pieces at fixed WORD positions and the printer writes the
image out. The pieces (6C08..6C0E): `([` and ` (` (6C08, 6C09), `,B` (6C0C), ` I` (6C0D),
`,X` (6C0E); the form table itself is at 6A10 (the word at 6C0B), six entries per row (6C0A).
Positions, as the record and the measured lines agree:

| word | character | holds | measured |
|---|---|---|---|
| 0-1 | 0..3 | the mnemonic, four characters | `SAX `, `SHA `, `REXO`, `MIN ` |
| 2 | 4..5 | `,X` when indexed | |
| 3 | 6..7 | ` I`, or the shift type / source register (`ROT`, `ST`) | `SHA   ROT`, `REXO  ST` |
| 4-5 | 8..11 | `,B`, or the destination register (`DA`) | `REXO  ST  DA` |
| 6 | 12..13 | ` (` for a literal or an indirect address | |
| 7.. | 14.. | the operand: name, number, generated label, then `-BASE` and the rest | `SAX           5`, `JAF           ,0001` |

So the columns are fixed character positions in a line image, and blanks are the unused
positions - which also answers whether the file holds tabs (it cannot: the image is
characters). Our emitter builds the same image per line: an array of 64 words, pieces
stored at these positions, printed with trailing blanks removed (6CC6 clears to blanks or
zeros - which, and whether trailing blanks are written, is measured on the first file-mode
probe). Nothing about columns is computed from the length of anything.

Actions read this tick: 6200 (an operator as the first element): `-` goes to the register
path as a sign, MIN (4F) ends the operand and the zero register code 0x14 becomes the
primary when a statement starts with `0` (`0=:T` is `COPY ... DT`, manual 3.2.2); the
register code 0x14 is therefore the zero register, between P (13) and AD (15).

## 5f. Input lines and the listing (**bytes**, 5EEC..5F6A)

The line reader fetches characters through B+0x12, strips bit 7 (5F2E), keeps the line in
the buffer, and writes the listing as the manual's section 7.1 says: when the list device
equals the object device (B-0x70 against B-0x6F) every source line is preceded by `%`
(5F06) and a blank, and when `@XREF` is on (B-0x26 holds the line count, B-0x21 the switch)
the line number is written first as five octal digits (5F1A..5F26: `SHA ROT 3`, `AND 7`,
`AAA 0x30`, five rounds), then the source. Carriage return and line feed go out as 0x0D and
0x0A (5EFE..5F01), and a control character 0x17 or 0x0C ends the input (5F34..5F45:
end of file on paper tape and form feed). This is the listing format our `-l` option must
reproduce: `%` plus the line for a shared device, and five octal digits for `@XREF`.

## 5h. The lexer and the dispatch tables, decoded (**bytes**, 2026-10-15; names and comments are in the Ghidra project)

**Register B is a fixed base.** `NPL_START` (58F8) loads B = 5856 (the word at 5910) and B never changes. The words
B-0x20 .. B+0x13 (5836..5869, `B_ROUTINE_TABLE`) hold routine addresses, and every `JPL I k,B` calls through them:
B-0x1A `READ_SOURCE_CHAR`, B-0x12 `READ_ELEMENT`, B-0x0E `SCAN_ELEMENT`, B-0x02 `ENTER_SAVE_LINK`, B-0x01
`LEAVE_RETURN`, B+0x09 `BUFFER_PUT_BYTE_HIGHBIT` (an element code), B+0x0A `BUFFER_PUT_BYTE` (a character),
B+0x0E `TABLE_SEARCH_RANGE`, B+0x0F `TABLE_SEARCH_EQUAL`, and the rest as the plate comment at 5836 lists. The other
B-relative words are the compiler's state.

**Table lookups.** `TABLE_SEARCH_RANGE` and `TABLE_SEARCH_EQUAL` take the word after their `JPL` as a pointer to a list
(a range list: one word a range, high byte the low bound, low byte the high bound; an equal list: one word a value),
ended by FFFF. They return A = the 0-based position of the first match, or the number of entries when nothing matches,
and return past the inline word (`cd 62` is `COPY SL DP AD1`; Ghidra shows it as `RADD SL DP`). The caller then jumps
with `RADD SA DP` (`cc 2a`, P := P + A) into a list of `JMP`s. All 17 such dispatches have comments in Ghidra.

**First stage: characters to elements** (`LEXER_FILL_ELEMENT_BUFFER`, 5D44). The elements of a statement are written into
the element buffer (55EC): a code byte with bit 7 set, then the characters of the element.

- A-Z (only capitals: 5D53..5D58), 0-9 and `&` go to the name and number scanner at 5DE1.
- CR: under `@ICR` (B-0x55) it is skipped; else it is taken as a `;` (5DA7..5DAB).
- The characters `space` to `/`, `:` to `@` and `\` are looked up in `LEXER_CHAR_TABLE` (5E8A, index char-0x20,
  char-0x2A, char-0x44). A word there: top 4 bits the kind, low 12 bits the value; FFFF is illegal.
  - kind 1, one element: `"` 3F, `(` 6A, `)` 6B, `+` 47, `,` 42, `.` 57, `;` 3A, `?` 41, `@` 0A.
  - kind 2, maybe two characters: `-` 48, `/` 4A, `:` 3E, `<` 5E, `=` 5B, `>` 59, `\` 6C. The next character is read and
    the pair looked up in `LEXER_TWO_CHAR_OPERATORS` (5D27): `-,` 4E, `/\` 4B, `:=` 44, `<=` 5D, `=:` 45, `>=` 5A,
    `<<` 62, `>>` 5F, `\/` 4C, `><` 5C (codes in 5D32). Then `>>=` 60, `<<=` 61 and `:=:` 46 by one more character.
    A pair that is not there: the first character alone, and the second is read again.
  - kind 0, a code of its own at 5D84 + value: `%` comment to the end of the line; `*` (5D89) is a MAC line (element 0B,
    the rest of the line copied) when the element before it is `;` (3A), `:` (3E) or nothing, else the multiply (49);
    `'` (5E6A) a text, element 40, every character copied up to the next `'`, a CR inside kept; `#` (5E46) character
    constants, elements 38, 39 and 3C (below, "The # character constants").
  - FFFF: `!` and `$`.
- Every other character (lowercase, `[ ] ^ _`, and above) goes to 5DE0 -> 5E83: ERROR IN ELEMENT. A tab is read as a
  blank (measured, Y660; the conversion is not in this routine).

**The quote is not a string.** `"` is the element 3F, and what follows it is lexed as ordinary elements: names cut to five,
numbers, operators. The closing `"` is 3F again. So a quote "ends at `;`" because `;` ends the statement, and "ends at
`%`" because `%` is a comment. `" * CH5CP"` is a quote, then `*` after an element that is not `;`/`:` (the multiply),
then a name.

**A quote whose data expression fails before any name is read** is ERROR IN DATA EXPR with no element, at the start of a
statement and inside a SUBR alike (measured 2026-10-17, probes QB01..QB12, from unit J25): `" *)KILL A B`, `" *"`, `" *"A`,
`"*"`, `" *)`. A quote that reads correctly and is then no statement (`"8SCSI"`, Y323) stays ILL. STATEMENT.

**The name and number scanner** (5DE1, `NAME_SCANNER_STATE_TABLE` 5EA3): class 0 letter, 1 digit, 2 `&`, 3 `.`, 4 `#`,
5 `-`, 6 other; entry = word[7*state + class], next state in the top 4 bits, action = 5D84 + low 12 bits. A name keeps its
first five characters (the rest are read and dropped, 5E22); digits then a letter make a name (5ESCO), and more than five
characters there are ERROR IN ELEMENT (5E28); `&` starts an octal number; digits `.` digits `#` [`-`] digits is one element
3D. Ends: element 35 (a name), 36 (a number, base 8) or 37 (base 10, the `@DEC` mode), 3D.

**Second stage: elements to kinds** (`SCAN_ELEMENT`, 669B). It reads the buffer one element at a time: 0A and 0B (command,
MAC line) as they are; 35 a name, packed six bits a character and looked up (the statement words come out of the lookup,
codes 1D..39); 36/37 and 38/39 become a constant (code 3B, kind 1, value in B-0x39); 3C and 3D kind 2 or 3; 3A and the
operators 3E..6C as they are; anything else is ERROR IN COMPILER.

**Message names, the listing after RBUS, the end of the text** (measured 2026-10-17):
- ILL. OPERATION for an operation the register cannot do names the last name the statement read: `V/`, `V+`, `A:=V/` name
  `-V-`; `A:=` names `-A-` because A is that name (VO01..VO08, X01). A store to a name that is not declared names that
  name: `A=:B=:C+1+1...` is ILL. OPERATION -C- (Y526..Y529, built 2026-10-31).
- In the listing the first message after an RBUS has an empty line in front, as a second message has, outside a SUBR and in
  the next SUBR alike; before any RBUS it has not (LS01..LS11, EF05, VO02).
- When the source ends inside a SUBR, or after a refused statement outside one, with no RBUS, and the last line written was
  an instruction, the closing `%` stands after 14 blanks; after an error's empty line, a MAC line or nothing it is plain
  (EF01..EF04, LS01..LS07, Y78, Y399, J05). Read from these results; where the binary does it is not read.
- A label outside a SUBR (not after a refused statement) is refused like an executable statement: ILL. STATEMENT, the rest
  of the statement is lost, and the compiler is then in the state after a refused statement (the next SUBR refused, RBUS
  taken, later labels global; GK01..GK05).
- A statement that is the constant `0` and nothing else writes nothing; `5` is `SAA 5`, and `A:=0` is `COPY DA` (ZR01..ZR07,
  N09).
- A FOR whose start value is in error (`FOR X:=D0 TO D0+3 DO`, D0 not declared: ILL. OPERATION -D0-) skips the rest of the
  statement and is not opened, so its OD is ILL. ELSE/FI/OD and the body is compiled as plain statements (FR01..FR07).

**The line lost after an ERROR IN ELEMENT** (measured 2026-10-17, probes EE01..EE12, units J01 J03 J05 J24): the line after
an ERROR IN ELEMENT is lost, but its first statement (up to its first `;`) is read through the element scanner, as the error
recovery reads one statement into its buffer: a character with no element there (`$NAM , 0`, `DF$NUM , 0`, `AB $`, `12$`) is
an ERROR IN ELEMENT of its own and the line after it is lost in turn. A bad character after the first `;` gives nothing
(`AB;$`, `)KILL A; A=$PAR +1; ]` in J05). A `%` comment is not read, nor a lost MAC line (`*<*+$N -1`, EE13 EE14, J02).
A command line there is still taken (F05).
The same holds for a statement lost after an error that has read the line end (a lone `"`, `A:=1"`): a character with no element
in it is still ERROR IN ELEMENT, and the message names the last name read, which is still that of the statement before
(`A:=1"` then `]` is ERROR IN ELEMENT -A-; QD01..QD04, units J01 J02).

**Text skipped by a false @LIB** (measured 2026-10-17, probes LB01..LB08, LD01..LD07, unit J24):
- Only `@LIB` (one level deeper) and `@ELIB` (one level up, or the end of the skip) act there. Every other command does
  nothing: an `@MAC` starts no block, so the lines after it are read as source (in skip mode), and an open block at the end
  of the file gives no message of its own, only END OF FILE (LB01 LB03).
- A character with no element there (`$`, `]`, a lowercase letter) is ERROR IN ELEMENT as anywhere, the line after it is
  lost, and the skip ends at every depth: the source after it is compiled, and a later `@ELIB` does nothing (LD01..LD03,
  LD06, LD07; J24, where a false `@LIB` at line 1078 is ended by the `$` of `)MCDEF MPRVT $FLG` at line 2816).
- The listing leaves out the lines read in the skip, the `@ELIB` that ends it and the line of an ERROR IN ELEMENT that ends
  it; the `@LIB` line and the message are listed (LB06, LD01, LD04, LD07).

**A command line lost with an error** (measured 2026-10-17, probes QC01..QC09): an error that has already read the line end
(a lone `"`, `A:=1"`) throws the whole next line away, and a command line goes the same way: `@MAC` and `@EOF` there have no
effect and the line after them is read as source. A command is element 0A, carried out by the main loop when it reaches it as
a statement (case 4 at 5AFD), so a thrown-away command does nothing. An error that has not read the line end (`" *A`, QC08)
leaves the command line alone. Ours reads the whole source first and acts on `@MAC`, `@DEC`, `@OCT`, `@ICR` and `@CR` while
reading, so after a lost command it reads the rest again from the next line with the modes from before it (`lose_command`).
Under `@ICR` (where a line end is no statement end) this is not measured. A line after a too-long line is different: a command
line there is still taken (F05).

**Labels, names and PSID around a refused statement** (measured 2026-10-17, probes GL01..GL18, PS01..PS05):
- After a refused statement outside a SUBR (the state where the next SUBR is refused) a label is taken. It is a global name,
  like an entry: it is not in `)KILL`, every jump to it is `JMP I (L1` (also a jump before it, GL12), it stays after RBUS and a
  later SUBR that defines it again gets DOUBLE DEF -L1-. A message then shows the label without a SUBR name: `L1+2 ERROR`.
- A name that is a variable or a SYMBOL constant is no label, in a SUBR and outside one: `V: A:=1` is read as the expression
  `V` (`LDA V`, `LDA I (V` for a global, `SAA 5` for a constant), the colon is ILL. STATEMENT and the rest of the statement is
  lost (GL13..GL16, GL18). A pointer before a colon is DOUBLE DEF (GL17).
- A PSID that belongs to no DISP is ILL. STATEMENT in a SUBR, outside one and after a refused statement; outside a SUBR it does
  not make the next SUBR refused (PS01..PS05). A DISP that failed still has its PSID (Y654).
- A jump target first named in that state (`GO`, `IF ... GO`, `GOSW`) is a global name too: `JMP I (HB`, and a test against
  zero is `SKP` and `JMP I (HB` instead of `JAZ HB` (GF02 GF03 GF06 GF09). A name in a quote is not changed by it (GF01 GF04
  GF10).
- A POINTER declared outside a SUBR (at module level or in that state): its own word, `"RP"`, is reached through a literal,
  `STT I (RP`, `LDA I (RP` (GP01 GP02 GP04 GP05; a pointer of the SUBR is `STT RP`, GP03). Followed (`A:=RP`, `RP:=A`) it is
  ILL. OPERATION -RP-, and `GO RP` is ILL. OPERATION, as for a global ARRAY POINTER (GP05 GP06, Y10 Y12).

**Measured 2026-10-18 from the version J units** (probes in brackets):
- A quote costs the bytes of its whole text in the 128 byte statement buffer, not of the first 95 characters; a 183 character
  line `"SLP1+SLP2+...` is BUFFER FULL (BF01..BF06). When the 127 characters that were read already overflow the buffer, the
  rest of the line is what the BUFFER FULL throws away: no ERROR IN ELEMENT and no lost line after it. The listing shows such a
  line cut at 128 characters, the TOO LONG message under it with one line end in front whatever came before, and the rest as the
  next line. The TOO LONG message stands after 14 blanks only when the statement before it was an expression statement or a GO
  (LB, LC series); after a label, a declaration, an IF or nothing it has none.
- A statement that starts with a name that is a defined label is DOUBLE DEF -NAME-, with `NAME`, `NAME=...` and in a SUBR or
  outside; as an operand (`A:=NAME`) it stays ILL. OPERATION (DF01..DF12). A bare name that is the last statement of the file
  loses the @EOF line: END OF FILE (OF01..OF04).
- A statement that starts with a number and then an operator (`5/3`, `110000/110000`, `0+3`, `0*3`) is ILL. OPERATION with no
  name; a bare `0` is not loaded first, and a shift word after it is named (`0 SHZ 1` is -SHZ-) (OP01..OP14).
- The first argument line of a CALL stands after 14 blanks, the others do not (CL01..CL14).
- A quote after a period, `REG."NAME"`, with NAME a DISP name: a pointer is read as a field of the base (`LDA ,X NAME`), an
  INTEGER or an ARRAY is its address as a literal (`LDA (NAME`), a DOUBLE is ILL. OPERATION -,NAME-; a pointer written
  `REG.NAME` is ILL. OPERATION (NQ XD XE XF probes). An address in a quote that fails names the last name the quote looked up
  (`T+"BWRTC-BRRDR"` is -BRRDR-, not the value 0).
- An unclosed quote that stops at any operator the data expression cannot take is ILL. ELEM with the last name read, and the rest
  of the line is read (UQ01..UQ16).
- A name that is only quoted (`A:="LBL"`) and never defined stays after the RBUS of its SUBR; the SUBR that defines it later lists
  it in `)KILL` at the place of its first mention, before the names that SUBR entered (KP01..KP07). A SUBR entry list that names
  it makes a new name (units U14 U16 U19 U25 U26 U40).
- Names met in an initializer (`INTEGER P:=(NAME)`) outside a SUBR are not entered in a `)KILL` line (FW01..FW05).
- When a file ends inside the text of a block write, the text file holds the whole 512 byte blocks; when the CR of a line end
  is the last byte of a block the line stays without its end (unit J07).

**A refused statement outside a SUBR** (read 2026-10-17 at 5AC9..5ACC, measured with probes GH01..GH24): for an operator
element the main loop compares the element with 0x56; a larger one (`.` `=` `<` `>=` `><` `>>` `(` `)` `\`) goes straight to
ILL. STATEMENT at 5B19 and never reaches the expression handler 5F9B (pointer at 5B20). So such a statement does not put the
compiler in the state where the next SUBR is refused (ours: `ghost`); `:` and `,` behave the same (measured, the lower bound
of the range is not read). `=:`, `+`, `-`, `/`, a number, `A:=1` and a closed quote are refused by the expression handler and
do put it in that state. The lookup that turns the element into the kinds of the range table 5A32 (01..0B) is not read.

**Dispatch in the main loop** (`MAIN_LOOP` 5AB7): `MAIN_ELEMENT_KIND_RANGES` (5A32) on the kind, then for a statement word
`STMT_DISPATCH_TABLE` (5A39, the handler of each code 1D..3A) and `STMT_CODE_RANGES` (5A57: 2A..39 executable, 24..29
BASE..RBUS, 1D..23 declarations, 3A `;`). The tables and the computed jumps carry plate and end-of-line comments in Ghidra.

**Where our lexer (src/npl/compiler/npl.c `lex_source`) differs from this**, measured with the probes Y659..Y670:

| What | Real | Ours | State |
|---|---|---|---|
| lowercase, `! $ [ ] ^ _` | ERROR IN ELEMENT, the statement and the next line lost | upper-cased, or an operator | fixed (Y659 Y661 Y662 Y663 Y670) |
| tab | a blank | a blank | equal (Y660) |
| names with digits first | as described | equal | equal (Y667 Y669) |
| the quote | one element, its inside lexed as elements | one token with raw text, lexed again in `parse_quoted` with the same element rules | open: the quote is still one token |
| a control character in a quote | ERROR IN ELEMENT | the same now | fixed (Y665) |
| `-,` | one element 4E, the complement | one element now | fixed (Y664, R22) |
| `1.5` | one element 3D | one element now (`lex_number_tail`, the states below) | fixed (Y666, Y676..Y699) |
| `'text'` over a line break | one element, the CR kept | the same now | fixed (Y668, Y683) |
| `TAD:=-1.5` | ILL. OPERATION -TAD- | the same | equal (Y696); the sign path at 6200 is not decoded |
| `#A` at the end of a line | the line end is the second character (CR), the statement goes on | the same now | fixed (Y703, Y717..Y719) |
| `###...#` | element 3C, a text up to the next `#` | with no closing `#`: to the end of the source, END OF FILE | equal (Y701, 2026-10-31); a closed `###...#` is not measured; no real source uses it |
| a register after an operand | ERROR IN EXPR. naming it | the same now | fixed (Y712..Y716) |

**The # character constants** (5E46, then `SCAN_ELEMENT` 669B). `count` is B+0x3A, and the jump is on
T = 2*count + (character is not `#`); the `AAT 1` at 5E4D runs for a character that is not `#`. The characters come
from `READ_SOURCE_CHAR` (5EE8) as they are, the line end as CR (015), and nothing is pushed back at the end (5E78):
every character read belongs to the constant, and the lexer goes on with the next one at 5D51.

| T | Source | What happens | Element and value (669B) |
|---|---|---|---|
| 1 | `#AB` | put A, read B, put B, end (5E55) | 39: first byte << 8 plus the second (6708) |
| 0 then 3 | `##A` | the second `#` counts, put A, end (5E61, 5E63) | 38: one byte (670F) |
| 0 then 2 | `###` | put `###`, then every character up to the next `#` (5E5B, 5E68, 5E66) | 3C: kind 2, no value (6715) |

What that gives, all measured: `#AB` 40502, `##A` 101, `#A#` 40443, `#AB+1` is `LDA (40502` and `AAA 1`.
`#A` at the end of a line is 40415, and as the CR is used up the statement goes on at the next line (`X:=1` there is
ERROR IN EXPR. -X-, Y717). `##` at the end of a line is 15, and `#` alone takes CR and the first character of the next
line (`LDA (6530`, Y719).

`#AB#` and `#AB#C` are `#AB` and then a second `#` constant: `#` CR R (the R of the next line) or `#C` CR. Both use up the
line end, so the statement runs into the next line and ERROR IN EXPR. -A- names line 4 (Y702, Y711). Built 2026-10-31: a
`#` constant that uses up the line end carries the number of the next line, because it ends after that line end.
`###` with no `#` after it reads to the end of the source and takes the appended `@EOF` with it: the statement is never
compiled and the compile ends at END OF FILE (Y701, built 2026-10-31).

The manual (M 2.1.2.2) describes only `##A` and `#AB`. None of the 142 NPL sources on this machine (the SINTRAN sources
and the units) uses `###`, `#AB#` or a `#` at the end of a line outside a comment: those probes come from reading the
branches of 5E46, not from a program. A `###` text that IS closed by a later `#` (element 3C, kind 2) is not measured
and not built: what it writes needs a probe on the oracle.

**Which lexer forms real code uses** (counted 2026-10-15 over the 142 NPL sources on this machine: the SINTRAN sources
NPL-SOURCE and NPL-SOURCE-2 in the NDInsight repository and the units; comments, MAC lines, `@MAC` blocks and `)` command
lines left out, `#` constants taken out before quotes are counted):

| Form | Lines | State |
|---|---|---|
| names that start with digits (`7D1U0`, `8ZSCS`) | 7594 | equal (Y667, Y669, the units) |
| `#AB` and `##A` character constants | 149 and 48 (`@MAC` blocks counted in) | equal (M12, M13, R07, Y700..Y710) |
| `-,` the complement (`CFORM-,`, `R01-,=:R01`) | 17 | equal (Y664, R22) |
| a `'text'` over line ends (`14-MRES-SEGADM.NPL` 668) | 1 | equal (Y720, made of those lines) |
| `)MCDEF` macro blocks | in U06, U28, U36 | equal (the units) |
| floating constants, lowercase, tabs, `&` with 8 or 9, `!` `$` `[` `]` `^` `_` outside MAC text | 0 | equal where probed; not used by real code |

The one "float" the count found is a page header inside a printed listing, not code.

The same count for the constructs that had no probe: `FOR X DO WHILE ...` (a `FOR` without `TO`) is in 19 units, `@LIB` with
`-,` (`@LIB CXCPU-,`) in U36 and `DISP name=0` in U37, and those units are equal with the real compiler. `@XREF`, `@MODE`,
`@FLO32` and `@FLO48` are in none of the 142 sources.

**Floating constants** (`NAME_SCANNER_STATE_TABLE` 5EA3, rows of 7: A-Z, 0-9, `&`, `.`, `#`, `-`, other). After the
digits (state 2) a `.` goes to the fraction (state 3) and a `#` to the exponent (state 4, written as `E`); `&` there is
ERROR IN ELEMENT. In the fraction a digit is kept, `#` goes to the exponent, a letter, `&` or `.` is ERROR IN ELEMENT, and
`-` or anything else ends the element 3D. After the `#` only a digit or `-` may come. In the exponent a digit is kept,
`-` or anything else ends it, the rest is an error. So `1.5E3` is ERROR IN ELEMENT (Y681) and `15#3` is `[15E3` (Y690);
`&1.5` is `[1.5` (Y698).

- In a data expression a floating constant as the first element (or `-` and one) is the whole expression, written
  `[1.5` or `[-1.5` (6518..6532): `REAL R:=1.5`, `REAL ARRAY RA:=(1.5,2.0)`, also `INTEGER IX:=1.5`. `1.5+2` writes
  `[1.5` and then ERROR IN DECL -R-, because after a declaration item only `,` or `;` may come (645B..6464).
  `2+1.5` is ERROR IN DATA EXPR (the float is class "other" in state 1). `SYMBOL S1=1.5` is ERROR IN DECL -S1-.
- In a statement the line writer (6B06) writes `([` (6C08) and the constant, and looks the mnemonic up with type 3. Only
  TAD has a group for type 3 in the emitter table: `LDF`, `FAD`, `FSB`, `FMU`, `FDV` (`TAD:=1.5` is `LDF ([1.5`,
  Y685; `TAD+1.5` is `FAD ([1.5`, Y688). A, AD and X: ILL. OPERATION naming the register (Y666, Y686, Y687). In a quote
  the text already has its `[`: `TAD:="1.5"` is `LDF ([[1.5` (Y697).
| a `*` inside a quote | the multiply (element 49), read by the data expression | the same now | fixed (quote lexed with `in_quote`) |

### The data expression (`EVAL_DATA_EXPR` 6510, state table `DATA_EXPR_STATE_TABLE` 65BE)

A data expression (a SYMBOL value, a list item, the inside of a quote) is read by a state machine. Each element gets a class
from the equal list 64F9 and the class words at 6502:

| Class | Elements |
|---|---|
| 0 operator | `+` `-` `*` `\` (codes 47 48 49 6C) |
| 1 constant | a number, a constant name, a DISP field with a value (code 3B) |
| 2 name | any other name (codes 03 05 04), an address for MAC |
| 3 other | everything else: a register, a key word, the name of a DISP that failed |

The entry for state and class is the word at 65BE + 4*state + class: bits 15-12 the new state, bits 11-0 an offset from 6563
to the handler. The start is state 0, operator `+`, value 0.

| State | operator | constant | name | other |
|---|---|---|---|---|
| 0 | keep, 1 | apply, 2 | write, 3 | error |
| 1 | error | apply, 2 | write, 3 | error |
| 2 | keep, 1 | error | error | end: a constant |
| 3 | keep, 4 | error | error | end: an address |
| 4 | error | sign and number, 3 | sign and name, 3 | error |

- **apply** (656B): value + v, value - v, value * v (MPY), or value shifted left 8 and v added (`SHA 8`, `ADD`), so
  `1\400` is 1000 (Y672).
- **write** (6585): a value that is not 0 is written first, then the name with its sign; the name is bare when the value is
  0 and the operator is `+` (`3-3+VB` gives `VB`, Y675).
- **sign** (`WRITE_DATA_SIGN` 65A2): `+` or `-`; any other operator is ERROR IN DATA EXPR. So `V*W`, `NOTDEF*2` and `2*NAME`
  are errors.
- **error** (65B3): ERROR IN DATA EXPR names B-0x30, the last name looked up in the statement. When the expression read no
  name, that is the last name before it (`A:="*"` names A).
- A leading `+` or `*` is an operator in state 0: `+5` is 5, `*5` is 0 (Y673, Y674).
- Not copied: the first-element test for a float constant (codes 3C 3D at 6518) and the call to 6679, which runs only when
  B-0x23 is set and records the name (not verified what reads that list).

Our copy is `dexpr` in src/npl/compiler/npl.c.

## 6. What is NOT found yet

- How the bare word `IF` (`SHR`, `MIN`, `OCT`, `DEC`, `CLEAR`) reaches its comma entry: the
  lookup compares both name words exactly, so either the lexer adds the comma for words that
  are MAC built-ins, or a second lookup is made. Where to read: the lexer actions behind the
  table at 5E8A, and the reader's first-character path 66A3..66BC.
- The remaining expression actions (6209..6298: the writers for load, store, swap,
  arithmetic, shift, bit and the relations) and the declaration value forms (table 6434).
- The line printer that flushes the 64-word image (which routine, and whether trailing
  blanks are written) - the first file-mode probe answers the second half directly.
- The `@LIB` include-flag handling inside the handlers 5B29, 5B79, 5B6D, 5B6F.
- The code region 0x0400..0x1200 (compiled routines with the `59 82 0C 06 04 07` pattern =
  `LDX -0x7E,B; STA 0x6,X; STZ 0x7,X` before many calls): the statement handlers for the
  control words most likely, with the message texts between them.
- The decoder is `tools/npl/decode-symtab.py FILE.BPUN START END` (word addresses in hex):
  it finds the image offset from the banner text and prints five words per entry.

## 5f. The statement buffer (**measured**, 2026-10-14, probes Y460-Y569 and the T, B, E, F, G, K, V series)

The compiler reads a statement into a buffer of **128 bytes** before it looks at it: all the text up to a `;`, to the end of the
line (when `@CR` is on) or to a comma. The end itself takes one byte. BUFFER_PUT_BYTE (6D91) stores a byte while the write index
(B-0x5D) is below the limit word at 6DC8 (0x0080), and ERR_BUFFER_FULL (6D9F) is the answer when it is not. The bytes one element takes
(a name is cut to its first five characters, as everywhere):

| element | bytes |
|---|---|
| name, reserved word, register | first five characters + 1 (`IF` 3, `THEN` 5, `WHILE` and `INTEGER` 6) |
| decimal number | every digit + 1 (`1` 2, `12` 3, `12345` 6) |
| octal number | the `&` and every digit (`&777` 4) |
| character constant | `#AB` 3 |
| `+ - * / ( ) , . :` and every operator of two or three characters (`:=` `=:` `><` `>>=` `<<=` `/\` `\/`) | 1 |
| a quote | 1 for the opening quote, the elements inside, 1 for the closing quote if there is one |
| text in single quotes | length + 1 |
| blanks, comments | 0 |
| the end of the statement | 1 |

A statement of exactly 128 bytes and its end gives the error, because the end is the 129th byte. The comma is the end of a fill:
the names of a list, the entries of a GOSW table and the items of a DATA list are read a chunk at a time, so a table of
64 entries is no trouble (probe Y32). `ERROR, BUFFER FULL` is reported with the line of the byte that did not fit plus one. Then the
compiler **throws the line it was reading away from that byte, and the whole next line** (V1..V8): the `;` does not save the rest of
the statement, and a statement on the next line is lost with it. The same happens without `@ICR`.

**Measured 2026-10-31** (probes OS01..OS27, QP01..QP09, OT01..OT13, LF232..LF239; the junk probes of the R, B, F and G series
are all equal now):
- The line of every message is the line where the statement ends, plus one; under `@ICR` that may be several lines after the
  element at fault (`#AB #AB ...` over four lines then `;` on the fifth: the `;` line; Y534, Y558).
- Inside a SUBR a statement that starts with `+ := =: /\ :=: \/ /` is ERROR IN EXPR. with no name, alone, doubled or with
  an operand after it. A `-` with an operator, a register or the end after it is ILL. OPERATION with no name; `-1` and `- 1` are
  the constant. A relation (`>< >>= = >= <`) there stays ILL. STATEMENT. Outside a SUBR all of them are ILL. STATEMENT.
- After a finished expression that wrote text, a quote or a number is ERROR IN EXPR. with the last name read, and a name inside
  a quote counts: `"ABC" "ABC"` and `"ABC" 1` are -ABC-.
- A store to a name that is not declared names that name (`A=:B=:C+1...` is -C-).
- An operation on a bare 0 names the operand after the operator when it is a name or a register (`0/X` -X-, `0/V` -V-), and
  nothing for a constant (OP07..OP13). `0+X` with a register is valid and writes `RADD  SX` with no destination field.
- The leftover of a too long line (from the 129th character on, as the listing shows it) goes through the buffer after the first
  BUFFER FULL has thrown it away: when it alone is 130 bytes or more with its end, it is a second BUFFER FULL on its own line, and
  the line after it is lost too (129 bytes no, 130 yes: LF236, LF237; Y513).
- The listing leaves a NUL character out of the line it shows (Y605).

**The lines of an `@MAC` block** go through the same reading as every other line (probes L125..L130, unit U06): a line of 126
characters or less is copied; a line of exactly 127 gives ERROR, BUFFER FULL (the line and its end do not fit in the 128 bytes),
is not copied (the empty line the error writes stands in its place) and the next line is lost with it; a line of 128 or more
gives `***** TOO LONG INPUT LINE` and then BUFFER FULL at the same line, the empty line stands in its place and the next line is kept.
The message has no blanks in front of it inside a block.

**ELSE after GO.** STMT_ELSE (6034) compares the handler of the statement before it (B-0x63, copied from B-0x64 at the top of the
main loop, 5ABB) with STMT_GO (6130) and writes the jump over the else part only when they differ. The end of a line and a `;` are
statements of their own, so `GO L1` and `ELSE` on two lines give the jump, and `GO L1 ELSE` on one line does not (probes S1..S10).
The end that an error has read while it skipped the rest of a statement is not a statement: after a GO that failed, ELSE on the next
line writes no jump (unit U06).

## 5g. The declaration mode and PSID (**measured**, probes Y594.., unit U38; the code is STMT_DISP 62DD and STMT_PSID 6321)

The compiler keeps a mode for declarations in B-0x42 (1 in a SUBR, 2 outside, 4 inside a DISP). A DISP that is read well saves
the old mode in B-0x44 and sets 4; PSID gives B-0x44 back to B-0x42. A DISP that fails (ILL. DISP) saves nothing, so a PSID after it
puts back the mode that an EARLIER DISP saved, or 0 when there was none. In mode 0 the declarations after the PSID are written as
always (`B1=*;0`, and listed in `)KILL`) but the name cannot be used: `B1:=1` is `ILL. OPERATION -B1-`. SUBR and RBUS set the
mode again, so the damage ends with the routine. A name declared before the PSID, in the failed DISP, is an ordinary name. Not found:
an array declared in the failed DISP (`A1:=2` is ILL. ELEM there), a second DISP in mode 0 (ERROR IN DATA EXPR -name-), and what
other statements do in mode 0 (probe Y603).

**Measured 2026-10-31** (unit U38, which is now equal, and probes DM01..DM10 that check each rule alone):
- A name declared in mode 0 that starts a condition is ILL. OPERATION -NAME-, not ERROR IN IF (`IF WF><0`, `IF WF=0`).
- `MIN "HP"` with HP declared in mode 0 is ILL. OPERATION -HP-.
- `FOR CN DO` with CN declared in mode 0 opens the loop and writes its start label; its OD is ILL. OPERATION with no name and
  writes nothing.
- A name of mode 0 alone as a statement is ILL. OPERATION -NAME-, and the statement after it is NOT lost (an unknown name there
  eats the next statement).
- A label defined in mode 0 is not in `)KILL`, so it outlives the RBUS: in a later SUBR `GO ER` is ILL. OPERATION with no name
  and `ER:` is DOUBLE DEF -ER-.
- The name of a DISP that failed is not killed either: a later `DISP SW=...` with the same name is ILL. ELEM -SW- (the first one
  was ILL. DISP), and that DISP counts as failed for its PSID.
- In mode 0 a GO through a local POINTER is written as usual (`GO HP` is `JMP I HP`); a GO to a label is ILL. OPERATION.
- WHILE with no DO open whose test fails to load (`WHILE X+DT<<5`, DT not declared: ILL. OPERATION -,DT-) gives only that
  message, and the next line is read (its OD is ILL. ELSE/FI/OD).
