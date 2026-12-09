# PLANC-100 F: the longest line it reads (measured 2026-12-09)

Why: the real PLANC-100 F refused the screen library `runtime/screen-planc/VTLIB.PLNC` with
LINE IS TOO LONG at a 159-character comment line, then ILLEGAL SYNTAX on the next line (BUGS.md
P38). The 2026-10-18 measurement (probes FLN14, FLN15, FLM09, `planc100-f-vs-g-2026-10-18.md`)
had found 149 read and 150 refused, but only for a code line ending in blanks, with no tab.

How: `tools/oracle/planc100-oracle.sh --batch` with `ORACLE_NO_RUN=1` (compile only), on nd100x
with a copy of the SMD pack `BIGDISK0-K-100.IMG`, compiler PLANC-100-F00. Every probe is the
same 9-line module; only line 6 changes:

    MODULE llc149
    INTEGER ARRAY : stack(0:300)
    INTEGER : a
    PROGRAM : main
    INISTACK stack
    <line 6>
    2 =: a
    ENDROUTINE
    ENDMODULE

Length = characters of line 6 without the line end. The probes kept in the repository are in
`tests/oracle100-fe` (listed in its MANIFEST) with the real compiler's messages as `.diag`.

## Results

| Probe | Line 6 | Length (bytes) | Real PLANC-100 F |
|-------|--------|----------------|------------------|
| LLC149 | `% xxx...` comment, no closing `%`, no trailing blank | 149 | read, 0 diagnostics |
| LLC150 | the same | 150 | LINE IS TOO LONG (line 6), EXPRESSION DOES NOT STORE A VALUE (line 7) |
| LLC159 | the same | 159 | LINE IS TOO LONG (line 6), then on line 7 NOT PREVIOUSLY DECLARED "XXXXXXXX", EXPECTS ":" ILLEGAL SYNTAX "END OF STATEMENT", IDENTIFIER ALREADY SPECIFIED/DECLARED "END OF STATEMENT"; 11 LINES COMPILED (10 for the others) |
| LLN148 | `1+1+...+1 =: a`, leading blanks, no trailing blank | 148 | read |
| LLN149 | the same | 149 | read |
| LLN150 | the same | 150 | LINE IS TOO LONG, then EXPRESSION DOES NOT STORE A VALUE on line 7 |
| LLT143 | tab, then `% xxx...` | 143 | read |
| LLT144 .. LLT150 | the same | 144 .. 150 | LINE IS TOO LONG (all seven) |
| LLU143, LLU144 | `%`, tab, `xxx...` | 143, 144 | read |
| LLU145 .. LLU149 | the same | 145 .. 149 | LINE IS TOO LONG (all five) |
| LLV137, LLV138 | tab, tab, `% xxx...` | 137, 138 | read |
| LLV139 .. LLV143 | the same | 139 .. 143 | LINE IS TOO LONG (all five) |

## What it says

- **The limit: 149 characters are read, 150 are LINE IS TOO LONG**, the same for a comment
  line, a code line with no trailing blank (these probes) and a code line ending in blanks
  (FLN15, FLM09). PLANC-500 G reads 255 and refuses 256 (`lexer-real-2026-10-15.md`, LEX87).
- **A tab counts as the blanks it becomes**, at the tab stops the lexer already has from
  PLANC-500 G (`src/fe/lexer.c` `tab_stop_after`: 8, 14, 30, ...): a tab in column 1 is 7 blanks
  (LLT: 143 read = 149, 144 refused = 150), a tab in column 2 is 6 (LLU: 144 read, 145 refused),
  two tabs from column 1 are 7 + 6 = 13 (LLV: 138 read, 139 refused). So F uses the stops 8 and
  14 as well; the stops above 14 are not measured on F.
- **Past 151 characters the rest is not dropped**: see the next section, measured for every
  length from 150 to 160 and at 170, 200, 255, 300, 301 and 450. Built in our compiler.

## The rest of a line of 151 characters or more (measured 2026-12-09, second round)

Probes, same 9-line module. In LLA (comment) and LLB (code: `1 =: a`, blanks to place 140) the
character at place p from 141 on is the letter `A`..`Z` number (p - 1) mod 26, so the name in a
message says which places were carried over. LLW: the same as LLA with a tab in column 1 (7
blanks). LLD: a comment line, and line 7 is `bb =: a` (`bb` not declared). LLE: a comment line
up to place 151, then `cc =: a` from place 152 and `dd =: a` at the end of the line. LLF: a
comment line up to 151, then `abcdefghijklmn =: a`.

| Probe | Line 6 (places) | Real PLANC-100 F |
|-------|-----------------|------------------|
| LLA150, LLB150, LLD150 | 150 | LINE IS TOO LONG (6); the line end goes with it: line 7 is read after the dropped line (warning on 7; LLD150: only EXPRESSION DOES NOT STORE A VALUE, no message for `bb`); 10 LINES |
| LLA151, LLB151 | 151 | LINE IS TOO LONG (6), nothing more; 11 LINES |
| LLD151 | 151 | LINE IS TOO LONG (6); the messages for `bb` are on line **8**; 11 LINES |
| LLA152 .. LLA160, LLB152 .. LLB160 | 152 .. 160 | LINE IS TOO LONG (6); on 7 NOT PREVIOUSLY DECLARED "V" (152) .. "VWXYZABCD" (160), EXPECTS ":" ILLEGAL SYNTAX "END OF STATEMENT", IDENTIFIER ALREADY SPECIFIED/DECLARED "END OF STATEMENT"; 11 LINES |
| LLA170, 200, 255, 300; LLB170 .. 300 | 170 .. 300 | as 160, the name shown as "VWXYZABCDE": ten characters of it |
| LLW152, 153, 155, 158 | 152 .. 158 counted with the tab as 7 | as LLA of the same counted length |
| LLD155 | 155 | as LLA155 on 7, then the messages for `bb` on **8**; 11 LINES |
| LLE300 | 300 (rest 149) | LINE IS TOO LONG (6), EXPRESSION DOES NOT STORE A VALUE (7); no message for `cc`; 11 LINES |
| LLE301 | 301 (rest 150) | LINE IS TOO LONG (6), LINE IS TOO LONG (7), nothing more; 11 LINES |
| LLE450 | 450 (rest 299) | LINE IS TOO LONG (6), LINE IS TOO LONG (7), nothing more (no message for `dd`); 12 LINES |
| LLF170 | 170 | LINE IS TOO LONG (6), EXPRESSION DOES NOT STORE A VALUE (7); 11 LINES |

What it says:

- **The real compiler takes 151 places of a line at a time.** A line of 150 is LINE IS TOO LONG
  and goes with its line end. A line of 151 or more: the first 151 places are dropped with the
  message, and the line end is not. **The rest, from place 152, is a line of its own**: it has
  the next line number, it is counted in LINES COMPILED, and every later line is numbered one
  higher (LLD151, LLD155). At exactly 151 the rest is empty: the line end alone is that line.
- The rest is checked again as a line: 149 places are read (LLE300), 150 are LINE IS TOO LONG
  again (LLE301); 299 are cut again, one more line counted (LLE450).
- A tab counts as its blanks for the cut too (LLW: the same letters at the same counted places).
- What follows the message is the PLANC-100 F error catcher already built (`next_line_joins` in
  `src/fe/parse.c`): the words up to the end of statement are skipped and the last is read
  again (LLE300 and LLF170: `a` alone, the warning; LLA: the name alone, NOT PREVIOUSLY
  DECLARED). After two LINE IS TOO LONG in a row nothing more of that statement gives a message
  (LLE301, LLE450); how the real compiler's code does that was not read.
- A name longer than ten characters is shown in ten (LLA170 .. LLB300). Ours shows the whole
  name: not built, so LLA300 and LLB255 lie in `tests/oracle100-fe` with their real `.diag` but
  are not in the MANIFEST (BUGS.md P38).
- Not measured: a tab inside the carried rest (ours counts its stops from the rest's first
  place, as for a new line), and a too-long line inside an `$INCLUDE` file on PLANC-100 F (ours
  drops it with its line end and stops reading that file, as for PLANC-500 G).

Kept in `tests/oracle100-fe` and its MANIFEST: LLA151, LLA152, LLA155, LLA160, LLB152, LLW152,
LLW155, LLD150, LLD151, LLD155, LLE300, LLE301, LLE450, LLF170. Before the change our compiler
gave all of these line 6 and one warning on line 7 (the whole line dropped with its line end);
LLE450 failed after the lexer change alone (an extra NOT PREVIOUSLY DECLARED "DD" on line 8)
until the catcher change.

## The screen library

With the one 159-character comment line of `VTLIB.PLNC` wrapped (no other line of the file
reaches 150), the real PLANC-100 F compiles it with `ORACLE_INCLUDE` = `runtime/screen-planc/100`:
`2073 LINES COMPILED.  0 DIAGNOSTICS.` The load step after it stops with undefined entries, as a
library module with no main program must. `tests/screen/line-length.sh` (ctest
`screen_line_length`) fails when a file of `runtime/screen-planc` has a line of 150 or more.
