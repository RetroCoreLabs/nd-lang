# A condition word where a statement of an inner list starts (2026-12-11)

Found by the parser test `tree.random_words_give_a_tree` (plan H3): `FOR OVERFLOW` made our parser
loop until memory ran out. The statement list inside a construct skipped to a word of symbol kind
18H to 2FH and stopped in front of it (`stops_catcher` in `src/fe/parse.c`); for the six condition
words (kind 2EH: ASSERTFALSE, OVERFLOW, POINTERERROR, RANGEERROR, ROUTINEERROR, STACKERROR) nothing
then took the word, so the list read it again forever.

## Probes

Each probe is this program with line 5 replaced:

```
MODULE m
INTEGER ARRAY : stack(0:100)
ROUTINE VOID,VOID : p
INTEGER : a
<line 5>
1 =: a
ENDROUTINE
ENDMODULE
```

| probe | line 5 (and 6) |
|---|---|
| FT01 | `IF a = 1 THEN OVERFLOW` / `ENDIF` |
| FT02 | `DO OVERFLOW` / `ENDDO` |
| FT03 | `IF a = 1 THEN 1 =: ROUTINEERROR` / `ENDIF` |
| FT04 | `FOR OVERFLOW` / `ENDFOR` |

Run with `tools/oracle/planc500-oracle.sh` (PLANC-500 G, VERSION G of June 9, 1986, under nd500x)
and `tools/oracle/planc100-oracle.sh --batch` (PLANC-100 F, shell lane of nd100x). Both compilers
printed the same lines:

```
FT01      5/P  *** ERROR   - EXPECTS "ENDIF" ILLEGAL SYNTAX "OVERFLOW"
          5/P  *** ERROR   - ILLEGAL SYNTAX "OVERFLOW"
          6/P  *** ERROR   - ILLEGAL SYNTAX "ENDIF"
         10 LINES COMPILED.       3 DIAGNOSTICS.
FT02      5/P  *** ERROR   - EXPECTS "ENDDO" ILLEGAL SYNTAX "OVERFLOW"
          5/P  *** ERROR   - ILLEGAL SYNTAX "OVERFLOW"
          6/P  *** ERROR   - ILLEGAL SYNTAX "ENDDO"
         10 LINES COMPILED.       3 DIAGNOSTICS.
FT03      5/P  *** ERROR   - ILLEGAL OPERAND FOR STORE OPERATOR "ROUTINEERR"
          5/P  *** ERROR   - EXPECTS "ENDIF" ILLEGAL SYNTAX "ROUTINEERR"
          5/P  *** ERROR   - ILLEGAL SYNTAX "ROUTINEERR"
          6/P  *** ERROR   - ILLEGAL SYNTAX "ENDIF"
         10 LINES COMPILED.       4 DIAGNOSTICS.
FT04      5/P  *** ERROR   - ILLEGAL SYNTAX "OVERFLOW"
         10 LINES COMPILED.       1 DIAGNOSTICS.
```

## Rule taken

A condition word where a statement of the list inside a construct starts ends that list with no
message. The construct then wants its end word (EXPECTS "ENDIF" ILLEGAL SYNTAX "OVERFLOW"), the
body around says ILLEGAL SYNTAX for the word and skips the rest of the statement, so the end word
on the next line is ILLEGAL SYNTAX too. Built in `stmt_list_closers` (`src/fe/parse.c`); ours now
gives FT01 to FT03 line for line, and the unit case `tree.condition_word_ends_inner_list` checks
them.

FT04 is another path (BUGS.md B13, closed 2026-12-11): the error is in the head of the FOR, not in
its body list. The real FOR (`08009B27`) reads its head in `0800D69F`; the error there goes to the
catcher `0800D6A7`, which reads symbols to the end of the statement and then reads the body
(`08009CFC`); the ENDFOR on line 6 closes the loop. Seen in an nd500x trace of the PLANC-500 G
compile. Ours: `parse_for_statement`. FT04 is in `tests/oracle/exp` and `tests/oracle100-fe` and in
both MANIFESTs.
