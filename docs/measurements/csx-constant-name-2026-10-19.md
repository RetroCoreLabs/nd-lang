# A $CONSTANT name at the start of a statement, and the statement behind it (2026-10-19)

Oracle: PLANC-500 G on nd500x (`tools/oracle/run-probes.sh`). Probes `tests/oracle/pre/CSX01` to `CSX22`.

## What the rows showed

The failed-$-command mechanism (`recovery-2026-10-15.md`) was not the cause. In CSX01, CSX04,
CSX05, CSX07 to CSX10 the name `ka` is a plain use of an existing constant before the first
MODULE; there is no failed command. Ours gave MISPLACED STATEMENT "KA" and skipped the line.

The same happens with no constant at all (CSX11 `7`, CSX12 `7 7`): before the module the
refused statement is read as an expression, like inside a module (MAC04):

1. MISPLACED STATEMENT "name" (or `""` for a number);
2. the warning EXPRESSION DOES NOT STORE A VALUE when the expression stores nothing;
3. what stands behind the expression is the NEXT statement, on the same line: a number
   (CSX05, CSX12, CSX15 `ka 7 8` gives three pairs), a name, or a word that starts a statement.
   `ka = 2 7` is the pair for `ka = 2` and the pair for `7` (CSX01).

Words behind the expression: a type word (CSX20 `7 INTEGER : q`), MODULE (CSX21, CSX07) and
IF start the next statement after the warning. RETURN does not: `7 RETURN` is MISPLACED
STATEMENT "" and ILLEGAL DATA TYPE with no warning (CSX22).

## MODULE with no name (CSX07, CSX16 to CSX19)

`ka MODULE` / `MODULE m`: the first MODULE ends its line, and the real message is
IDENTIFIER ALREADY SPECIFIED/DECLARED "MODULE" on that line. Alone (CSX16 `MODULE` then
`MODULE m`) or with `;` (CSX17) or a blank line (CSX18) it is the same single message. The
word is its own name; the next line's word is not taken (CSX19 `MODULE` then `m`: the `m`
gets NOT PREVIOUSLY DECLARED "M"; that probe never printed a summary line).

## Built

- `parse_module_items`: the refused statement before the module goes through
  `misplaced_value` (parse.c).
- `misplaced_value`: a number or a statement word (`next_statement_word`) behind the
  expression no longer cancels the warning and starts the next statement.
- `parse_module`: MODULE with no name on its line.

## Open

- CSX22 (`7 RETURN`: ILLEGAL DATA TYPE) is kept with its real result, not in the MANIFEST.
- CSX06 and CMD27 never finish on the real compiler: left alone.
- Statement words other than type words, MODULE, IF and RETURN behind a misplaced
  expression are not measured.
- CSX19 never finished; not in the MANIFEST.
