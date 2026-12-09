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
- **Past 151 characters the rest is not dropped** (LLC159, and LLT149, LLT150 with a tab): the
  diagnostics of line 7 name an identifier of as many `X` as the line was longer than 151
  (LLC159: 159 - 151 = 8; LLT149: 149 + 6 - 151 = 4; LLT150: 5), and the compiler counts one line
  more. The 151 is worked out from these three probes only; at 150 (LLC150, LLN150, LLT144,
  LLU145, LLV139) nothing is carried over; lengths 151 to 158 are not measured. NOT BUILT in our
  compiler (BUGS.md P38): ours drops the whole line and gives only the follow-on warning of
  line 7.

## The screen library

With the one 159-character comment line of `VTLIB.PLNC` wrapped (no other line of the file
reaches 150), the real PLANC-100 F compiles it with `ORACLE_INCLUDE` = `runtime/screen-planc/100`:
`2073 LINES COMPILED.  0 DIAGNOSTICS.` The load step after it stops with undefined entries, as a
library module with no main program must. `tests/screen/line-length.sh` (ctest
`screen_line_length`) fails when a file of `runtime/screen-planc` has a line of 150 or more.
