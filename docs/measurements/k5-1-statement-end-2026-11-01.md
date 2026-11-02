# K5-1 and the G "7 WORD" / inner-declaration cases, read in the code (2026-11-01)

Static reading only. Nothing was run. F = PLANC-100 F00 in Ghidra (`/PLANC-100-F00.PROG`,
word addresses `ram:xxxx`, data space `BANK2::xxxx`). G = PLANC-500 G00
(`nd500/planc-500-g00.asm`, `nd500/planc-500-g00.dom`). Builds on
`planc100-f-start-2026-10-18.md` (sixth look) and `recovery-2026-10-15.md`.

**Result (2026-11-02): the K5-1 rule is read and built** (section 0). Sections 1 and 1b are the
reading that led to it; the hand-runs in 1b.7 and 1b.8 are void (they forgot the dropped line).

## 0. The rule (read in code; matches all 36 probes of `tools/oracle/compare-f-probes.py`)

For a scanner error in the first word of a line in a routine body (FSZ, FSY, FSX, FSW probes,
line 6 `9B =: b`):

1. The scanner's error exit `ram:04b6` zeroes the line buffer cells `13a4`/`13a5` (`04b9`,
   `04ba`); the raw character reader `0883` then reads a new line (`0889`-`088d`). The rest of
   the bad line and its CR are gone: no end of statement is made for it.
2. The error comes back in the statement tail of the statement before (`ram:1cd7`, error word
   `1cd8` = `JPL I [1ce3]` = `1c3a`). The body list's catcher `1c3a` runs in state 3 (a routine
   body starts in state 3, `34f3`-`34f6`; INISTACK keeps it): it reads words (`54cb` -> `514b`)
   until an end of statement (2F: CR or `;`) or ENDROUTINE (2D) (`1c43`-`1c4c`), puts that one
   back (`1c4d`, `54af`) and resumes after the error word, at `1cd9` (`1c4f`).
3. `1cd9`-`1cdb` compare A with 2FH. A holds what `54af` loaded: the address of the previous
   history node (`54b3`); the nodes lie in data from `1c43` on, four words each, so A is never
   2FH. The tail takes "not an end of statement" and puts back AGAIN (`1cdd`): the read pointer
   now stands on the last word before the stopper.
4. The list (`1cdf` -> `1c51`) reads that word as the first word of a statement, with the
   stopper right after it.

So: the last word skipped before the line end is a statement on its own. A number or a name:
EXPRESSION DOES NOT STORE A VALUE (FSZ01, FSY03, FSX05, FSW05, FSW09, FSW10, FSW12). ENDIF,
ENDFOR, THEN: MISPLACED STATEMENT, because the state is still 3 (the order check `1fc4` wants 4)
and no warning (FSZ04, FSW01, FSW02, FSW04, FSW07, FSW11, FSY06, FSX07). `)`: ILLEGAL SYNTAX ")"
(FSZ03). A routine name: a call, EXPECTS "(" (FSX04). DO (FSW08, FSX06): a DO loop starts, and
the ENDFOR later gives EXPECTS "ENDDO" ... and ILLEGAL SYNTAX "ENDFOR". IF alone (FSW06): an IF
with no condition. Nothing skipped (blank line, `;`, ENDROUTINE first): the word read again is
the line end before the bad line, and nothing happens (FSY01, FSY05, FSY07, FSZ07).

Built in `src/fe/parse.c`, `next_line_joins`. LIMIT: a scanner error that is not in the first
word of its line, and a second scanner error while the catcher skips, are not read.

## 1. F: what was read

### 1.1 The expression statement `ram:5b72`-`5c4c` (the warning at `ram:5be2`)

Decoded in full (Ghidra had it as undefined bytes; it is now disassembled in the project).

- Entry `5b72`, frame through pool `5bee` (`ee3d`), its error catcher at `5b76`: on an error
  (A non-zero) it calls `5bf0` and goes out through `5bef`/`5bf1` (`ee54` / `ee5a`).
- `5b80`-`5bac`: reads the expression (pool `5bf3`); if the symbol kind that comes back is 4 and
  the top 4 bits of `[node+1]` are 0xD, it takes the `5b90` branch (code 0x33, `5bf4`, then
  `5bf6`, `5bf7`) and patches `[node+0xD]` (`5ba4`-`5bab`). Otherwise `5bad` (`5bf9`).
- `5baf`-`5bbf`: `5bfa`, then the node `[5bfb]`. If the top nibble of `[node+1]` (after a shift of 4)
  is 4 the node to test is `[node+4]`, otherwise the node itself (cell `B-0x79`).
- The tests that lead to the warning (`5bc0`-`5be1`), node N = `B-0x79`:
  1. `(([N+1] << 4) >> 12)` is 2, and `(([[N+6]+1] << 4) >> 12)` is not 7; or that first test fails -
     both paths go on to 2;
  2. the low 7 bits of `[[N+2]+2]` (kept in `B-0x77`) are neither 0x54 (`++`) nor 0x55 (`--`);
  3. `[[N+2]+1] >> 12` is 0x0B.
  All three: `5be2`-`5be8`, code 0x20, text pool `5bfc` (`1c98`), raiser `[5c47]` = `2079`.
  (Correction to the sixth look: test 1 with "top 4 bits of [node+6] are 7" jumps AWAY to
  `5c36` when it is 7 - the warning needs it NOT to be 7.)
- Test 3 failed: `5bea`-`5c2e` - top nibble (after shift 4) of `[N+1]` must be 1, the low 3 bits of
  `[[N+2]+1]` non-zero, and the 6-bit field `([[N+2]+0xD] << 6) >> 10` (cell `B-0x76`) none of
  1, 2, 0x1B, 0x1C, 0x2B, 0x2C, 0x27, 0x1D-0x1F, 0x33, 0x30. Then the same warning
  (`5c2f`-`5c34`, code 0x20, text `1c98`, raiser `[5bfd]`).
- `5c36`-`5c45`: the normal end (`5c49`, `5c4a`, `5c4c`, `[5c4b]` gets `[node+3]`).

This routine only looks at the node it is given. It does not read or skip symbols. So the
question "which node does the joined line hand to it" is decided before it is called.

### 1.2 The outer statement list `ram:1c36`

- Frame `1cb3` (`ee3d`). Main part at `1c50`: `1cb9` (`514b`) reads the next symbol, kind in A.
- Kind 3 (a type): `1c5e`, routine `[1cba]` = `1e5e`.
- Every other kind: jump table at `BANK2::1dcb` (pool `1cbb`), one word per symbol kind, index =
  kind. The kinds are the same as G's (`frontend-map-2026-10-15.md` section 0), checked entry by
  entry:

| Kind | Arm | Routine |
|---|---|---|
| 01, 03, 0F, 10, 12 | `1c63` | put back (`[1cb7]` = `54af`), then: parse state `[1bdf]` = 4: expression statement `5b72`; otherwise declaration `[1cbd]` = `299f` |
| 02, 04, 07, 30, 36 and more | `1c6f` | `[1ce4]`, then the expression statement `5b72` |
| 11 | `1c80` | `33f4` |
| 13, 14, 15, 16 | `1c74`, `1c77`, `1c7a`, `1c7d` | `2733`, `2842`, `2555`, `265e` |
| 17 IF | `1c83` | `3f8b` |
| 1C CASE | `1c86` | `4008` |
| 1F FOR | `1c89` | `41d9` |
| 20 DO | `1c8c` | `425f` |
| 25 WHILE, 26 GO, 27 ASSERT, 28 ON | `1c8f`-`1c98` | `42b0`, `42cb`, `42f7`, `4312` |
| 2A MODULE, 2B ENDMODULE | `1c9b`, `1c9e` | `20c7`, `21ed` |
| 2C, 2D, 2F, 37 | `1ca1`, `1ca3`, `1cb0`, `1caa` | not decoded |
| all others (00, THEN 18, ELSIF, ELSE, ENDIF 1B, ENDFOR 23, ...) | `1cb1` | code 0x0D, not decoded further |

- Its catcher `1c3a`: when the error code is non-zero, nothing more. When it is 0: if the state
  `[1bdf]` is 2 or less, return at once (`1c4f`); otherwise read symbols (`[1cb6]` = `54cb`) until
  kind 2F (`;` / line end) or 2D (ENDROUTINE), put that one back (`54af`) and return. This is the
  same rule as G's `08004628`.

### 1.3 The inner statement list `ram:1ce7`

Frame `1d4c`; catcher `1ceb`: puts back the symbol (`[1d4d]` = `54af`) and ends (`[1d4f]` = `ee5a`)
or passes the error on (`ee54`), chosen by `B-0x79` and the code (`1cf0`-`1cf7`). Same shape as
G's `08004892`. Main part `1cf9`: reads a symbol (`514b`), dispatches through the table
`BANK2::1e3b` (pool `1d52`); its arms (`1d05`-`1d4a`) call the same routines (`1d53` = `5b72`,
`1d54` = `3f8b`, `1d55` = `4008`, ...). After a statement `1d3b`-`1d47` read on while the symbol is
2F. Table `BANK2::1e3b` itself: NOT decoded.

### 1.4 The two raisers

- `ram:2025` (errors): clears `[1c3f]`; if the cell `[1be3]` is 4 or 5 it sets it to 1
  (`2030`-`2038`); fills the frame for the writer `15ae` (a plain message, or with the symbol's
  text when the kind (`[sym+2]` low 7 bits) is not 2F, or the fixed text `1eff` "END OF
  STATEMENT" when it is 2F, `2046`-`2064`); then, if `[1be7]` is non-zero, a second message, code
  0x18, text `1f07`, through `2079` (`2065`-`206d`); then goes out with error code 0 (`206e`,
  `ee54`). So every error in F is raised with code 0, as in G.
- `ram:2079` (warnings): the same frame, no change of `[1be3]`, returns normally (`ee5a`).
- `[1be3]` is referenced from 27 places (`1ede`, `1fdf`, `2143`, `25d0`, `26d9`, `28d3`, ... `a924`);
  none of them read. It is not the order-check state; that is `[1bdf]` (section 1b.4).

### 1.5 The writer `ram:15ae`

Read to `1622`: it compares the message line `[14d6]` with the current line `[1419]` and, when
they differ, writes out the pending line first (recursive call `15e9`). No switch that drops a
message was seen in the part read; the rest (`1622` on) is NOT READ.

## 1b. F: second pass (same day) - the reader, the scanner error, the order check

### 1b.1 The scanner error goes OUT as an error (correction)

`planc100-f-start-2026-10-18.md` says the number scanner "carries on at `ram:0655`" after
ILLEGAL CHARACTER. That is wrong. Read in order:
- `0653` `JPL I [06c3]` = `14ef`. `14ef` calls `[14fb]` = `1599`; `1599` writes the message through
  `15ae` and then always ends with `SAA 0` / `JPL I [15ad]` = `ee54` (`15a7`, `15a8`): an error,
  code 0. The only way out without an error is when the cell `133b` is non-zero (`159c`-`159e`):
  then nothing is written. So `14ef` returns on its error path, `0654`.
- `0654` `JPL I [06c4]` = `04b6`, the scanner's own catcher code: it stores A (0) in `B-0x7b`,
  clears the cells `13a4`, `13a5`, `152f` (`04b9`-`04bb`), and goes out with that code through
  `ee54` (`04c6`, `04c7`). `0655` is not reached.
- The word reader `514b` calls the scanner at `515b` (`[51ca]` = `04b2`) with the error path
  `515c` `JPL I ee54`, and has no catcher of its own. So ILLEGAL CHARACTER in F reaches the
  nearest catcher above the word reader with code 0.
- CORRECTION (later the same day): `04b6` DOES drop the rest of the line. `13a4` and `13a5` are the
  line buffer's length and position: the raw character reader `0883` compares `[13a5]` with
  `[13a4]` (pool `08fd`, `08fe`; `0889`-`088b`), and when the first is not below the second it
  zeroes both and reads a new source line (`088d` on); otherwise it takes the next character from
  the buffer (`088c`, `JMP I [08ff]` = `0a49`). Zeroing both at `04b9`/`04ba` therefore throws
  away the rest of the line, CR included, and the next character comes from the next line. The
  CR of the line is never scanned, so no end of statement (2F) is made for it. Which of the two
  cells is the length and which the position is not settled; the effect is the same either way.
  `152f` (cleared at `04bb`): NOT READ.

### 1b.2 The word reader `ram:514b` and its history

- Two pointers: read `[1c41]`, write `[1c42]` (pool `51c7`, `51c8`). The history is a ring of
  nodes: `[node+0]` next, `[node+1]` previous, `[node+2]` symbol kind, `[node+3]` entry.
- `514f`-`515a`: when read is not equal to write, a word is given again from the history (kind
  from `[node+2]`, entry from `[node+3]`) and read moves to `[node+0]`.
- Otherwise `515b`: the scanner `04b2`; the scanner's token type selects an arm through the table
  `BANK2::217c` (pool `51cd`). Arms: type 1, 2 `5171`; 3 `51a6` (a number: symbol kind 2,
  `51ab`); 4 `51ae`; 5 `51c3`; 6 `51e9`; 8 `51fb`; 9 `5221` (kind 30, `(`); 0A `5226` (31, `)`);
  0B `522b` (34); 0C `5230` (kind 2F, end of statement); 0D `5235`; 0 and 7 `523e` (nothing,
  read on).
- While `[133b]` is non-zero, every scanner token except types 1, 2, 8 and 0D is dropped
  (`515e`-`516d`, and `523f`-`5241`). `133b` also silences `1599` (above). What sets `133b`
  (`0914`, `0e5c` refer to it): NOT READ.
- `523f`-`5249`: a new word is written into the node at `[1c42]` (`5243`-`5246`), and both
  pointers move to `[node+0]` (`5247`-`5249`, pool `5259` = `1c42`, `525a` = `1c41`). A scanner
  error on the way leaves the history untouched.
- Put back `54af`: read = `[read+1]` (one node back). `54cb` is only a call of `514b` (`[54d6]`).

### 1b.3 Line end and `;`

The character class table is at `BANK2::1671` (pool `082a`), one word per character: CR (0DH)
and `;` (3BH) are class 8. The scanner `04b2` dispatches on the class through
`BANK2::1661`: class 8 is `0781`, which gives scanner type 0C (`0781`-`0783`), i.e. symbol kind
2F. Every CR becomes an end of statement; no condition on it was found. The character reader
`07a7` drops control characters other than CR (`07eb`-`07f4`), skips `%` comments and joins a
line that ends in `&` (`07f5`-`0835`), and has the one-character put-back cell `[082e]` (`134f`).

### 1b.4 The order check `ram:1e5e` (MISPLACED STATEMENT in F - found)

Called from the outer list at `1c5e` for every kind except 3 (as G: `08004C5A`). It keeps the
parse state in `[1bdf]` (pool `1eda`) and dispatches by kind through `BANK2::1ea9` (pool `1edb`):

| Kinds | Arm | Does |
|---|---|---|
| 02, 04, 07, 17 IF, 1C CASE, 1F FOR, 20 DO, 25-28, 30, 36, 37 and more | `1f71` | allowed in state 3 or 4 (`1f71`-`1f81`); in state 3 with `[1fdf]` not 3 it calls `[1f5b]` first (`1f82`-`1f8b`); state becomes 4 (`1f9d`, `1f9e`); for ON (28) `[1fe0]` = 1 |
| 18-1B, 1D, 1E, 21-24, 29 (THEN, ELSIF, ELSE, ENDIF, INCASE, ENDCASE, EXITFOR, EXITWHILE, ENDFOR, ENDDO, ENDON) | `1fc4` | allowed only in state 4; state set to 4 (`1fc4`-`1fce`) |
| 11 (INISTACK) | `1fcf` | allowed when the state is 3 and `[1f60]` is 1 (`1fcf`-`1fe5`) |
| 03 `1ea7`; 12 `1fe7`; 13, 14 `1e86`; 15, 16 `1e7d`; 2A `1e69`; 2B `1fa0`; 2C `1f50`; 2D `1f1f` | | not decoded |
| the rest (00, 01, 05, 06, 08-10, 2E, 2F, 31-35, 38-3A, ...) | `1ff1` | no check |

Refused (`1ff3`-`1ffb`): the OLD state is written back to `[1bdf]` (`1ff3`, `1ff4`), and MISPLACED
STATEMENT (code 0x12, text `[201d]` = `1ca9`) is raised through `2025` with code 0. The outer
list catcher `1c3a` then sees the old state: 2 or less, nothing is skipped; above 2, the rest of
the statement up to the next 2F is skipped.

### 1b.5 The statement tail `ram:1cd7`

After every statement arm the outer list reads words while they are 2F (`1cd7`-`1cdc`, `[1cb6]`
= `54cb`), puts the first other word back (`1cdd`, `54af`) and returns (`1cdf`). It does NOT
require a 2F after a statement: whatever word follows starts the next statement. A kind-2F word
at the start of a statement goes straight to this tail (arm `1cb0` = `JMP 1cd7`).

### 1b.6 The expression statement swallows code 0 (differs from G)

`5b72`'s catcher `5b76`: a non-zero code goes on (`5b7e`); code 0 calls `[5bef]` = `89e6` (it
clears back-end state: bit 2 of `[x+3]` along the list at `[8a07]`, and the eight words at
`[8a09]`) and then RETURNS NORMALLY (`5b7a`-`5b7c`). Nothing is skipped and the outer list
catcher never sees the error. G's `0800D344` ends the statement instead (recovery-2026-10-15.md).

### 1b.7 The contradiction that is left

(Superseded: the hand-runs in 1b.7 and 1b.8 assume that `=:`, `b` and the CR of line 6 are still
read after the error. They are not - see the correction in 1b.1. Both hand-runs have to be
done again from that point.)


Following 1b.1-1b.6 by hand for FSZ01 (`9B =: b`, then `1 =: a`): the error of `9B` is raised in
the word reader and caught by the outer list catcher in state 3 or 4, which skips `=:` and `b`
up to the CR and puts it back; the tail then eats the CR, and line 7 is an ordinary statement
with no message. The real compiler gives EXPRESSION DOES NOT STORE A VALUE on line 7. So at
least one step above is misread, or a piece on the path is unread. Candidates, not checked:
which read raises the error (the tail `1cd7` of line 5's statement, or the list's first read
`1c51`); what the cells `13a4`, `13a5`, `152f` cleared by `04b6` hold for the scanner (a pending
CR or one character of look-ahead would be enough to move the line end); whether the number arm
(`0586`) raises at `0653` for `9B` or at another site (`05bb`, `07a4`, `0875`).

### 1b.8 Third pass: how a catcher is reached and where it resumes

- The runtime's error return `ee54` (`ee54`-`ee59`) moves the return address back by one, so the
  call returns to the word right after it (the error word), and it stores A (the error code) in
  the caller's frame at `B-0x7b` (`ee59`). The normal return `ee5a` does not touch A.
- In the outer list every call is followed by an error word `JPL 1c3a` (`1c64`, `1c6a`, `1c6d`,
  ...) or `JPL I [1ce3]` with `[1ce3]` = `1c3a` (`1cd8`). So the catcher `1c3a` is entered with
  L = the word after the error word, keeps it in `B-0x78` (`1c3b`), and its end `1c4f`
  `JMP I B-0x78` RESUMES right after the failed call, as if the call had worked. This is the same
  as G's "resumes at once".
- The number arm (`0586`): for `9B` the first digit 9 is above 7, so `B-0x6c` = 1 (`058d`-`0594`);
  the letter `B` (`061f`-`0622`) with `B-0x6c` set raises at `0627` (`JPL I [05bb]`, error word
  `JPL I [05bc]`). The `B` has been read; the next character is the blank after it.
- The routine heading `34a6` sets `[1be3]` = 3 and `[1bdf]` = 3 (`34f3`-`34f6`): a routine body
  starts in state 3. INISTACK (`1fcf`) does not change the state, so line 6 of the probes is read
  in state 3.
- `[1f5b]` = `31ec`, called by the order check for the first executable statement in state 3
  when `[1be3]` is not 3, makes routine-entry code; it reads no words.

What follows from these, for FSZ01 (NOT a measurement, a reading): line 5's statement tail
`1cd7` reads the CR of line 5 and then `9B`; the error comes back at `1cd8` and goes to `1c3a`
in state 3, which reads `=:`, `b` and the CR of line 6, puts the CR back (`1c4d`) and resumes
at `1cd9`. There A holds what the put-back `54af` left in it: the address of the previous
history node (`54b3`), not a symbol kind. Unless that address happens to be 2FH, `1cd9`-`1cdb`
see "not 2F" and `1cdd` puts back a SECOND time, so the next statement starts with `b` again.

This does not fit the measurements either: `b` as a statement would set the state to 4 and get
the warning in every probe, but FSY07 (blank line 7), FSY05 (`;`) and FSY01 (ENDROUTINE) have no
second message, and FSX07 has MISPLACED STATEMENT "ENDIF" for line 7 - by the order check
(1b.4) that needs the state to be still 3 when ENDIF is read. So `b` is NOT read as a
statement, and the step that goes wrong is still among: the value in A at `1cd9`
(where the history nodes lie - their addresses are not read), the first read of line 6 (whether
`9B` is read by the tail `1cd7` or by `1c51`), and what INISTACK `33f4` reads ahead
(`33f7`, `340c`: it reads more than the name, through `[3443]` = `54e8`, the "expect a symbol"
routine).

## 2. F: what is still NOT READ for K5-1

- Why the first symbol of the line after a scanner error becomes a statement on its own (the
  measured rule of 2026-10-18). The token cells cleared by `04b6` (`13a4`, `13a5`, `152f`) and
  the symbol reader `514b` / put-back `54af` / skip reader `54cb` are where it must be; not read.
- The IF routine `3f8b` and the FOR routine `41d9`: not read, so the rows of FSZ04, FSX05, FSY06,
  FSX06 and FSW01-FSW12 are not explained by code.
- The inner table `BANK2::1e3b`, the arms `1ca1`, `1ca3`, `1caa`, `1cb0`, `1cb1`.
- The order check is found (1b.4) and keeps its state in `[1bdf]`, not `[1be3]`; what `[1be3]`
  (set from 4 or 5 to 1 by every error, `2030`-`2038`) is: NOT READ.
- The contradiction in 1b.7.

Next: read `514b`, `54af`, `54cb` and the cells `13a4`/`13a5`/`152f` against FSZ01, then `3f8b`
against FSZ04/FSX05/FSW05. If it stays unreadable, a run of the real compiler on nd100x with
an instruction breakpoint at `ram:5be2` and at `3f8b` for FSZ04 and FSX05.

Probes and real results (unchanged): `tests/oracle100-fe/FSZ04`, `FSX05`, `FSY06`, `FSX06`,
`FSW01`-`FSW12` (table in `planc100-f-start-2026-10-18.md`, last section).

## 3. G: `7 WORD` before MODULE (probes `tests/oracle/pre/CSX22`, `CSX25`-`CSX29`)

Read in `nd500/planc-500-g00.asm` and the symbol entries in `planc-500-g00.dom`.

### 3.1 The words' kinds (from the .dom entries: kind is the byte 3 before the name, class the top 4 bits of the word at entry+4)

| Word | Kind | Class |
|---|---|---|
| IF / ENDIF / CASE / FOR / DO / ENDFOR / WHILE | 17 / 1B / 1C / 1F / 20 / 23 / 25 | 0 |
| ROUTINE | 12 | 0 |
| MODULE | 2A | 0 |
| RETURN (entry `08013E28`) | 04 | 0B (word B0001804H) |
| OUTPUT (`0801373A`, five entries) | 04 | 0B (word B0001804H) |

### 3.2 The loop after an operand, `0800F143`

It reads the next symbol (kind in b.3CH, entry in b.20H):
- kind 4 with class 0B (`0800F167`-`0800F174`): a binary operator, branch `0800F1B3`, the value so far as the left operand;
- kinds 35, 39, 3A, 34, 33 (`:`, `0800F18A`), 3F, 3B, 40, 41, 44, 45, 46: operators;
- anything else (`0800F1B0`): the end of the expression, `0800FBE2`, which calls `0800C618`; an empty node there gives MISPLACED STATEMENT (descriptor `0800A8B8`, text `080090A4`).

So FOR, CASE, WHILE and ROUTINE END the expression `7`; RETURN and OUTPUT are taken INTO it as operators.

### 3.3 The warning, `0800D33C` (catcher `0800D344`)

- The expression parser `0800E416` is called at `0800D3F4`. An error inside it goes to `0800D344` and the warning code `0800D402`-`0800D4E3` is never reached.
- Site 1 `0800D45C` (descriptor `0800A424`, text `08009083`, raised through `080050C9`), node at b.18H: [node+4] bits 18-1B = 2; [[node+16H]+4] bits 18-1B not 7 (7 jumps to `0800D4E9`); [[node+6]+4] bits 0-6 not 54H/55H; [[node+6]+4] bits 1C-1F not 0B.
- Site 2 `0800D4D0` (descriptor `0800A430`, same text): [node+4] bits 18-1B = 1, [[node+6]+4] bits 10-12 = 0, field [[node+6]+24H] bits 14-19 not in {1, 2, 1B, 1C, 2B, 2C, 27, 1D-1F, 33, 30}.
- These are the same tests, value for value, as F's `ram:5bc0`-`5c2e` (section 1.1). That is a match of the constants; that the fields mean the same in both compilers is NOT VERIFIED.

### 3.4 What follows, per word

| Probe | Word | Read | Not read |
|---|---|---|---|
| CSX25 | FOR | ends `7` (3.2), warning (3.3), then FOR is a new statement: MISPLACED STATEMENT "FOR" (order check `08004C5A`), FOR parser `08009B27` | the order-check case address for FOR; the FOR steps that give ILLEGAL SYNTAX "END OF STATEMENT" and EXPECTS "ENDFOR" at MODULE |
| CSX26 | CASE | same path, CASE parser `08009752` | its steps |
| CSX27 | WHILE | same path; the WHILE parser `08009D1F` tests `08008E8C`, 0 gives WHILE NOT INSIDE LOOP (descriptor `0800A040`, text `0800A028`) through `0800500A` | that `08008E8C` is the loop depth (not verified); the order-check case for WHILE |
| CSX29 | ROUTINE | ends `7`, warning; kind 12 is a declaration word, so no MISPLACED for it | the chain EXPECTS "," / ILLEGAL SYNTAX "MODULE" / EXPECTS ":" / MISPLACED "M" |
| CSX22 | RETURN | taken as an operator (`0800F1B3`); its priority field [entry+24H] bits 1A-1D is 1 (word 05B00000H); at `0800F1D8`, a left operand whose type class ([[node+0AH]+4] bits 1C-1F) is 2 gives ILLEGAL DATA TYPE (`0800F1E6`, descriptor `0800A6BC`, text `08009040`) through `0800500A`; the error ends in `0800E41E` / `0800D344`, so no warning | the value of b.14H when called from `0800D3F4`, so that `7` takes exactly this path is NOT PROVED; what type class 2 is |
| CSX28 | OUTPUT | taken as an operator, priority 0B (word 2E700000H); after `0800F20C` calls `080114DE`, then `0800E416` for the right operand; a routine-shape test at `0800F255`-`0800F27E` (`080105EF`); no warning for the same reason as RETURN | the site that prints EXPECTS "("; why RETURN and OUTPUT part ways in the same branch |

The leading MISPLACED STATEMENT "" on every probe: the empty-node case of `0800C618` (3.2) is the one site with that descriptor found; that it is the one hit for `7` at module level is NOT VERIFIED.

## 4. The FIB probes (ILLEGAL SYNTAX ":" for `INTEGER ARRAY : t` in an inner block)

FIB13 and FIB15-FIB31 are in `tests/oracle100-fe`, not in `tests/oracle/pre`: they are PLANC-100 F results. No G version exists under `tests/` (searched by name). So there is no G measurement for this case.

- G: `:` is kind 33, an operator in the after-operand loop (`0800F18A`), and the inner list catcher `08004892` ends the list quietly (`recovery-2026-10-15.md`). What G prints for these sources: NOT READ and NOT MEASURED.
- F: in the outer table (1.2) kind 03 (INTEGER) goes to `1c63`: state `[1bdf]` 4 gives the expression statement `5b72`, otherwise the declaration `299f`. Whether the inner table `BANK2::1e3b` does the same for kind 03, and the code behind ILLEGAL SYNTAX ":" and the "T" / ILLEGAL OPERAND FOR STORE OPERATOR / ILLEGAL DATA TYPE / INCOMPATIBLE DATA TYPES messages that follow: NOT READ.

Real F results, for reference: every probe with `INTEGER ARRAY :` or `INTEGER :` or `REAL ARRAY :` gives ILLEGAL SYNTAX ":" first; then `"T"` for ARRAY with a name (FIB13, 15-17, 21, 27), INCOMPATIBLE DATA TYPES ":" for POINTER with `:` (FIB18, 30, 31), ILLEGAL DATA TYPE "" for ARRAY : 5 / ARRAY : n (FIB28, 29), ILLEGAL DATA TYPE "REAL" (FIB26), nothing more for `INTEGER : t, u` (FIB24); without the `:` the first message is ILLEGAL SYNTAX on the next symbol (FIB19, 20, 22, 23, 25).
