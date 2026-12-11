# The scanner of PLANC-500 G, read in its code (2026-10-15)

Read in `nd500/planc-500-g00.asm` (hex addresses), the tables taken from
`nd500/planc-500-g00.dom` (data address 08000000H + n is file offset 27000H + n). Nothing was
run. This is the specification for plan item C17: our lexer (`src/fe/lexer.c`) is to copy this
mechanism. Section 3 lists every place where ours differs; none of them is changed yet.
How errors are recovered from after the scanner reports one: `recovery-2026-10-15.md`.

## 1. Layers

### 1.1 Line reader `08001633`

- Fills the line buffer `08007137`; its length is `08007238`, the position `0800723C`; each
  line read adds one to the line counter `08007118` (`080016B7`).
- Every byte is ANDed with the mask `08007124`, which is 7FH; option bit 15 makes it FFH
  (`08002B67`, `08002B83`). Which option that is: not settled.
- NUL, LF and DEL are dropped when read (`080017DE`-`080017ED`).
- A tab becomes blanks up to the next stop of the table `08007B14`: 8, 14, 30, 40, 50, 60,
  70, 80 (`080017EF`-`08001848`); the next character lands in the column of the stop. A tab
  past the last stop gives no blank at all.
- Only CR ends a line. The CR is kept and handed out as a character (`08001882`).
- At 256 characters: LINE IS TOO LONG (`08007B40`), through `080035A8` (raises an error).

### 1.2 Character reader `0800142F`

Returns the character in the caller's `B.94H` and its class in W1.

1. The one-character put-back slot `08007126` (filled by `08003486`) is taken first
   (`080014D9`); a character from the slot skips steps 2-4.
2. Every control character below 20H except CR is dropped silently (`080014F3`-`08001505`).
3. `%`: a second `%` gives a literal `%`; otherwise it reads to the CR and gives the CR
   (`08001507`-`0800152A`).
4. `&`: a second `&` gives a literal `&`. Otherwise blanks (20H only) are skipped; a `%` then
   runs to the CR whatever follows it (`08001550`); then must come the CR - anything else is
   ILLEGAL CHARACTER (`0800156A`). After the CR the first character of the next line is read
   RAW from the line reader (`08001571`): not checked for `%`, `&` or control characters.
5. The character as read is kept unfolded in `08007125` (`0800157D`).
6. It is folded - 20H is subtracted when `(c & 60H) == 60H` (`0800158C`-`0800159F`) - unless
   `08008F68` or `08008F6C` is set (`08008F6C` is set while a macro body is recorded).
7. The class is taken from the table `08007914` (`080015DC`).

When `080073C4` is 1-3 the characters come from text at `08008F70` (`080034FA`), with class 15
as its end mark: macro or include text, not read in detail.

### 1.3 The character class table `08007914`

128 words, one class per character. The scanner's jump table is `080078D4`.

| Class | Characters | What the scanner does |
|---|---|---|
| 0 | control characters, `%` `&` `` ` `` `{` `\|` `}` `~` | `0800140E`: ILLEGAL CHARACTER |
| 1 | A-Z, a-z | `08000E6B`: a name |
| 2 | `_` | `0800140E`: ILLEGAL CHARACTER |
| 3 | `! " * + - / : < = > ? [ \ ] ^` | `08000F3B`: a run of operator characters |
| 4 | 0-9 | `08000F8A`: a number |
| 5 | `.` | `08000F3B`: a run of operator characters |
| 6 | `#` | `08001290`: a character constant |
| 7 | `'` | `0800132A`: a string |
| 8 | CR, `;` | `080013E3`: kind 0CH (end of statement) |
| 9 | `$` | `080013E8`: calls the command routine `08002203` |
| 10, 11, 12 | `(` `)` `,` | kinds 9, 0AH, 0BH |
| 13 | blank | `08001421`: skipped |
| 14 | `@` | kind 0DH |
| 15 | DEL | `08000E66`: skipped |

Folding comes before the lookup, so `` ` { | } ~ `` arrive as `@ [ \ ] ^`. `%` and `&` reach
class 0 only as the literals made from `%%` and `&&`.

## 2. The scanner `08000DEF`

Loop at `08000E38`: one character is read; `"` returns kind 7 while `08008F6C` is set
(`08000E4D`), otherwise the class decides. An error goes to the handler `08000DF7` (drops the
rest of the line, leaves an included file). Every token ends by putting the character after
it back (`08003486`).

- **Names** (`08000E6B`-`08000F38`): classes 1, 4 and 2 go on with a name; `-` and `:` only
  while `080070F4` is set (command mode). `_` followed by anything but a letter or a digit is
  ILLEGAL CHARACTER at once (`08000F00`); a `_` at the end is ILLEGAL CHARACTER (`08000F15`).
  No length limit: the first 10 characters go to `0800703C`, the first 20 to `08007600`
  (zero-filled through the descriptors `08007854`, `0800785C`; no reader of `08007600` found).
  Kind 1.
- **Runs of operator characters** (`08000F3B`-`08000F87`): start on class 3 or 5, go on while
  the class is 3 or 9 - so `.` starts a run but never goes on with one, and `$` goes on with
  one. The first 10 characters are kept in `0800703C`. Kind 2.
- **Keywords and operators** (symbol reader `0800BF1A`; kinds 1 and 2 at `0800BF6E`): there is
  no keyword table. The 10 characters are copied to `08011612` and looked up by `0800BD99`:
  hash `((c0 << 3) xor c2) & 7FH`, 128 chains, each entry compared on 10 bytes (`0800BDC5`,
  `0800BDDB`). Found: the symbol kind is the entry's +4 bits 0-6 (kind 4BH is a macro call,
  `0800C42C`). Not found: the entry `080114D4`, kind 1 (`0800BF9D`), for an unknown name and an
  unknown run alike. So keywords, operator words and runs are all predeclared symbols, matched
  on their first 10 characters.
- **Numbers** (`08000F8A`-`0800128D`), state in `B.48H` (0 integer part, 1 after `.`,
  2 exponent):
  - only the first 17 digits count (`08000FED`); later digits are ignored and not counted.
    Decimal value in `08008F50` (×10 + d, wraps at 32 bits), octal value in `B.28H` (shift 3,
    + d), mantissa in `B.5CH` (a double, ×10 + d); a digit above 7 sets a flag;
  - a second `.` is ILLEGAL (`0800103C`);
  - `B`/`b`: ILLEGAL after a point or with the flag set; the next character must not be class
    1 or 4 (`08001063`-`080010A4`) - `.` and `_` after `B` are allowed;
  - `E`/`e`: then `-` or a digit; anything else, `+` too, is ILLEGAL (`080010B1`-`08001142`);
    a second `E` is ILLEGAL;
  - any other letter: ILLEGAL (`08001147`);
  - `#` after the digits starts a based number `base#digits#` (`0800115D`-`080011F9`): a base
    outside 2-36 gives the message at `08007878` ("Illegal number base"; its descriptor's
    length is 12H, so the printed text may be cut: not settled); a digit is c-'0', anything
    else c-'A'+10; a value below 0 or not below the base is ILLEGAL; after the closing `#` the
    number goes on;
  - at the end (`08001200`): an exponent above 76 gives the message at `08007898` ("Exponent
    is too larg..."), tested before the sign is applied. No point and no `E`: an integer, kind
    3. Otherwise a real, kind 4: the mantissa is scaled by 10^(fraction digits - exponent)
    with repeated double multiplies by 10 and one double divide (`0800124C`-`0800127E`),
    result in `08008F54`;
  - any other class ends the number (`_` is then refused by the next scan).
- **Strings** (`0800132A`-`080013E1`): characters come through `0800142F`, so comments, `&`,
  `%%` and `&&` apply inside a string, and a CR is stored as 0DH. The UNFOLDED character
  (`08007125`) is stored in `08007046`, the length in `08008F5C`; `''` gives one `'`. Past
  index 8CH: INSUFFICIENT BUFFER SPACE FOR COMPILER (`0800764C`, through `080034C8`). An odd
  length gets a pad byte 0, not counted. Kind 5.
- **`#`** (`08001290`): the next byte comes RAW from the line buffer (`08001633`): no fold, no
  `%` or `&` handling. Kind 3, value in `08008F50`. At a line end the value is 0DH and the line
  end is used up; after a tab it is 20H.
- **`$`**: `08002203` reads a command word through `08002094` - classes 1, 3 and 4, folded, up
  to 20 characters (`080020F6`-`08002119`).

## 3. Where src/fe/lexer.c differs (2026-10-15; nothing changed yet)

| Real mechanism | lexer.c | Same or different |
|---|---|---|
| Only CR ends a line; LF, NUL, DEL bytes dropped (`080017DE`) | `take_eol`, `is_eol_char`, `rd` | NUL and DEL are dropped (built, probes LEX74, LEX75). LF alone ending a line is KEPT ON PURPOSE: SINTRAN files end lines with CR, host sources with LF, and the real rule would make every LF-only source one long line (a CR LF file reads the same either way) |
| Tab to blanks at the stops 8, 14, 30, ..., 80 (`080017EF`) | `rd`, `tab_stop_after` | BUILT 2026-10-15 (probes LEX86, LEX90: stops 8, 14 and 30 measured); `#` followed by a tab is the first blank; the later stops are read, not measured |
| A line of 256 characters or more: LINE IS TOO LONG | `lex_source` | BUILT 2026-10-15 (probe LEX87: 255 is read, 256 is not); the length is the source's, a tab counts one, a line joined with `&` of 254, 255, 256, 300 and 400 characters gives no LINE IS TOO LONG (probes LEX131 to LEX135, measured 2026-10-31) |
| Control characters below 20H except CR dropped silently (`080014F3`) | `rd` | BUILT 2026-10-15 (probes LEX74, LEX75; DEL too) |
| `%` comment, `%%` | `rd` | same |
| `&`: after the CR the next line's first character is read raw (`08001571`) | `rd` | BUILT 2026-10-15 (probes LEX91 `%`, LEX93 form feed: ILLEGAL CHARACTER; inside a string it is the literal character) |
| `& %%`: the `%` starts a comment (`08001550`) | `rd` | BUILT 2026-10-15 (probe LEX92) |
| `%%` and `&&` outside a string: class 0, ILLEGAL CHARACTER | `lex_source` | BUILT 2026-10-15 (probe LEX73) |
| Folding 60H-7EH before the class | `fold` | same |
| Names; the `_` errors | `lex_word` | same message; ours tests at the end of the name, not at the second `_` |
| Lookup on 10 characters through the symbol table | `find_keyword` | BUILT 2026-10-15 (probe LEX89: ENUMERATIO and ASSERTFALS are the keywords); `find_run` unchanged |
| `.` starts a run (`.+` is one token) | `lex_source` | BUILT 2026-10-15 (probe LEX76) |
| `$` goes on with a run (`+$` is one token) | `is_run_char` | BUILT 2026-12-11 with the macro body mode (`08008F6C`), `BUGS.md` K2-1 (probes LEX77, LEX136-LEX140) |
| Only 17 digits count | `lex_number` | BUILT 2026-10-15 (probe LEX79: 123456789012345678 prints 1567312775) |
| `7B.`, `7B_`: `.` and `_` are not part of the number | `is_glue_B` | BUILT 2026-10-15 for the octal number; what follows the dot is the expression parser's (probe LEX78, `BUGS.md` K2-2) |
| `base#digits#` and its messages | `lex_number` | BUILT 2026-10-15 (probes LEX80, LEX81: 2#101# is 5, 16#FF# 255, 36#Z# 35; "Illegal number base"; 8#9# is ILLEGAL CHARACTER); what the real scanner does after the closing # is not read to the end |
| Exponent above 76: a message | `lex_number` | BUILT 2026-10-15 (probe LEX82: "Exponent is too large" for 1.0E77, not for 1.0E76) |
| Real value: ND-500 double arithmetic as in section 2 | text only | the mechanism is now readable (`BUGS.md` B3) |
| String: unfolded, CR kept, `''`, pad byte | `lex_string` | same, but for tab and control characters (above) |
| A string of more than 140 characters: INSUFFICIENT BUFFER SPACE | `lex_string` | BUILT 2026-10-15 (probe LEX88: 140 is read, 141 is not) |
| `#`: raw byte; at a line end 0DH | `lex_char` | BUILT 2026-10-15 (probe LEX85: the value is 13 and the statement goes on on the next line); at the very end of the file an error of ours |
| `@`: kind 0DH (entry `08011474`) | `lex_simple`, PUNCT | same token, another form |
| `$` command word from classes 1, 3, 4 | `lex_directive`, `is_class3` | BUILT 2026-10-15 (probe LEX94: `$EJECT+` is INVALID COMMAND); the limit of 20 characters is not built |
| One-character put-back, read again after the `%`/`&` tests | `peek` | same effect |

## 4. Reading the listing

- The listing starts at `0800065C`: `08000000`-`0800065B` (the byte reader `08000013`,
  `0800017B`, `08000194`) is not disassembled, so how the file's bytes are read and the end of
  the file cannot be read here.
- An indexed operand prints as `addr+` without its register. From the bytes: E0-E3 index an
  absolute address by R1-R4, E4-E7 index `@B.disp` by R1-R4.
- Branch distances print as 64-bit values (`go $0xFFFF...71`); they count from the start of the
  instruction (checked against loop heads).
- `D LOOPI` on word counters (`0800125E`, `0800180A`): the `D` may be a wrong decode; not
  checked.
- The message descriptors give lengths 12H and 14H for texts that look longer: the printed text
  is not settled.

## 5. Not settled

The end of the file; `$` followed by a blank (probe LEX43); the macro and include text paths
(`080073C4` 1-3, class 15); who reads `08007600`; which option makes the mask FFH.

## Measured 2026-10-31 (K2)

- A `$` command word of 19, 20, 21, 22 and 30 characters (`$EJECT` followed by A, probes LEX125 to LEX129) and a 20 character word ending in a digit (LEX130): the real compiler gives INVALID COMMAND on all of them, so no length limit shows. The probes cannot tell a 20 character limit from none.
- Two lines joined with `&`, 254 to 400 characters in all (LEX131 to LEX135): the same messages for every length, no LINE IS TOO LONG.
- Our compiler matches all eleven (`planc_unit_tests`, 216 of 216).
- Full gates with `e2e_nd100`: 28 of 28 passed on 2026-10-31 (3577 s for `e2e_nd100`).
