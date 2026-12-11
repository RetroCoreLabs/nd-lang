# Lexer leftovers (C11), measured 2026-10-19

Real PLANC-500 G (`tools/oracle/run-probes.sh`, probes `tests/oracle/lex/LEX96` to `LEX124`) and real
PLANC-100 F (`tools/oracle/run-probes100.sh`, probes `tests/oracle100-fe/FLEX83` to `FLEX111`). The same
source was run on both; the real `.diag` and `.out` are kept beside each probe.

| Item | Real result (G and F agree unless said) | Probes | Ours |
|---|---|---|---|
| `$` then a digit or `+` in a statement, or at a line start | INVALID COMMAND; rest of the line gone | LEX96, 97, 101, 102, 124; FLEX83, 84 | built (`lexer.c`, `dollar_starts_command`) |
| `$` then `)`, `(`, `,`, `.`, `@`, `;`, `#` | the statement ends, the character goes with the `$`, the rest of the line is read | LEX98, 115 to 121; FLEX85, 102 to 108 | built (`lex_source`) |
| `$` at a line end; `$` and a blank at a line start | no message | LEX99, 100; FLEX86, 87 | same as before |
| unknown `$` word, with or without parameters; a 25-letter word | INVALID COMMAND (G: one message; F: a next line that starts with a number also gets EXPRESSION DOES NOT STORE A VALUE, K5-1) | LEX103 to 105; FLEX90 to 92 | G equal; F open |
| `%%` and `&&` outside a string | ILLEGAL CHARACTER | LEX106, 122, 123; FLEX93, 109, 110 | single case equal; two in a row G equal 2026-12-11 (BUGS.md C11), F open |
| `%%` inside a string | no message | LEX107; FLEX94 | equal |
| control characters 01H, 1FH, 0CH, DEL in or between words | dropped; two words become one name (`a` FF `b` is `AB`) | LEX108, 109; FLEX95, 96 | equal |
| control character inside a string | kept, no message | LEX110; FLEX97 | equal |
| `#` as the last character of a line | the character is 13, the statement goes on | LEX111, 112; FLEX98, 99 | equal |
| names longer than 10 characters that start like a reserved word | the reserved word (`ENUMERATIONX`, `ENDROUTINEX`) | LEX113; FLEX100 | equal |
| `assertfalsex` used as a value target | ILLEGAL OPERAND FOR STORE OPERATOR "ASSERTFALS" | LEX114 (G ends without a summary), FLEX101 | equal 2026-12-11 (BUGS.md C11) |
