# A data-element named like a standard routine (BUGS.md A6, T1508), 2026-10-18

Probes `tests/oracle/dcl/STD01`-`STD12` (older), `STE01`-`STE48`, `STF01`-`STF36`, `STG01`-`STG13`,
`STH01`-`STH21` (all but STD also in `tests/oracle100-fe`), real PLANC-500 G and PLANC-100 F
results next to them. STE/STF: `INTEGER : w, n`, then one of `1 =: w`, `w =: n`, `w(n) =: n`,
`w + 1 =: n` (STF only the first and the last). STG: the same uses with `w` NOT declared. STH:
`1 =: w` with `w` a standard word, not declared.

Measured: G and F give the same messages for all of STE, STF, STG and STH. The only G/F
difference in this area stays the one of STD07 and STD11 (G adds the warning
`ILLEGAL DATA TYPE "*ELSTR"` for a call `OUTPUT(...)` after `INTEGER : output`; F does not; not
built).

| Group | Words | What a use does after the declaration (and the warning) |
|---|---|---|
| keeps its old meaning | SIZE, NEW, ADDR, IND, BIT_SIZE, BIT_POSITION, MININDEX, MAXINDEX, CONVERT, FORCE, INSERT, APPEND, REMOVE | exactly what the word does when it is not declared (STG01-STG13 against STE13-STE16, STE37-STE44, STF01-STF10, STF15-STF18, STF25-STF30) |
| becomes the program's variable | ABS, NOT, SHIFT, PRED, SUCC, DISPOSE, OPEN, CLOSE, BIT, FILESIZE, BLOCKSIZE, MONITOR_CALL, INPUT, IN, AND, OR, XOR, OUTPUT, MOD | stores and reads are silent; `w(n)` is ILLEGAL DATA TYPE as for any non-array |

INISTACK declared was measured on 2026-10-19: it keeps its meaning too (`set-from-one-2026-10-19.md`
section 2), so the first group is 14 words. Why these 13 words and not the others is not known (the flag of
the entry in the real compiler is not read).

Built (`declare_how`, `keeps_meaning`, `store_operand` in `src/fe/parse.c`):
- for the 13 words the data-element is declared as before (storage, tool symbol) but the name is
  not entered, so later uses find the standard entry;
- as the target of a store the words SIZE, NEW, ADDR, MININDEX, MAXINDEX, CONVERT, FORCE, INSERT,
  APPEND, REMOVE, BIT_SIZE, BIT_POSITION and INISTACK give ILLEGAL OPERAND FOR STORE OPERATOR
  with the word (STG01-STG11, STH01-STH21; declared or not; the other standard words give ILLEGAL
  SYNTAX "END OF STATEMENT" or EXPECTS "(", which ours already did). T1508 matches.

After that 115 (G) and 106 (F) of these probes are in the MANIFEST files and match word for word.

Still different in ours (the first three also with the word NOT declared):
- `new =: n`: real adds the warning EXPRESSION DOES NOT STORE A VALUE (STG05); `new(n) =: n`
  adds ILLEGAL DATA TYPE "N" (STE39).
- `convert + 1`, `insert + 1` (also append, remove, force): real ILLEGAL SYNTAX "<word>", ours
  ILLEGAL DATA TYPE "+" (STG09, STG10, STF16, STF18, STF26, STF28, STF30).
- `1 =: monitor_call`: real says nothing (STH12), ours EXPECTS "(" ....
- STD06 `2 mod 3 =: n` with MOD declared: real EXPECTS "(" ... INVALID PARAMETER LIST "MOD".
- STD07, STD11 (G only): the warning `ILLEGAL DATA TYPE "*ELSTR"`.
