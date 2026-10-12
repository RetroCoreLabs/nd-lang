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
  the error count, B-0x64 the current statement handler (`JMP I -0x64,B` ends a statement).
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
6. two new lines, the error count B-0x5C increased (5990..5991), and for a fatal kind the rest
   of the line is skipped up to a `:` (5997..599A).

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
  the same words. **MIN is not in the table**: how `MIN` is recognised is a probe (it may be
  read as an identifier and handled by the statement code, or be missing from this version).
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
- The two entries `<44>IF` and `<44>SHR` carry a stray `,` (0x2C) above the name: the lookup
  must mask it or the words would never match. Read the compare at the lookup (675E) before
  copying the table into our compiler.

## 6. What is NOT found yet

- The lookup routine 675E and the hash function (the chain head index from the name).
- The text writer for declarations and operations (the mnemonic table at 6A28 is used from
  code near 6B06..6B30, where the `SAA`/`AAA` literal `SAAA` lies at 6D02 and `BSET` at 6B04).
- The `@` command table and the `@LIB` flag handling.
- The code region 0x0400..0x1200 (compiled routines with the `59 82 0C 06 04 07` pattern =
  `LDX -0x7E,B; STA 0x6,X; STZ 0x7,X` before many calls) - what they are.
- The decoder is `tools/npl/decode-symtab.py FILE.BPUN START END` (word addresses in hex):
  it finds the image offset from the banner text and prints five words per entry.
