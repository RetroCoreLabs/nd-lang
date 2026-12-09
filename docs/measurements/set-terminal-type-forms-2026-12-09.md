# SET-TERMINAL-TYPE: which forms of the line set what (lane 2, 2026-12-09)

Question: is `SET-TERMINAL-TYPE ,103` (as our docs and tests write it) a correct way to set the own
terminal's type, or must it be `SET-TERMINAL-TYPE,,103` as the manual's example has it?

Answer: both set the own terminal to 103. The form that is wrong is `SET-TERMINAL-TYPE ,,103` (a space
before two commas): it sets type **0**. `SET-TERMINAL-TYPE,103` and `SET-TERMINAL-TYPE 103` take 103 as
the terminal number.

## 1. The manual

ND-60.128.5 SINTRAN III Reference Manual, page 273 (NDInsight `Reference-Manuals`, lines 9309-9334):

- Format `@SET-TERMINAL-TYPE <terminal number>,<terminal type>`.
- Terminal number: decimal, default the user's own terminal. Type: decimal, -32768 to 32767, default 0.
- Only SYSTEM may name a terminal other than its own.
- Example: `@SET-TERMINAL-TYPE,,53` - "The user's terminal type is set to 53."
- Line 17614 (terminal types appendix): `@SET-TERMINAL-TYPE 49,164003B` sets terminal 49 to the octal
  number 164003B.

The manual does not say how a space or a comma after the command name is read.

## 2. The command processor code (L-VSX-500 carve)

NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/`:

- 3COMT record 97 (`command-processor/cmdtable-L07.generated.md`): `SET-TERMINAL-TYPE`, kind 0 (the
  routine reads its own parameters), routine `075302` CSTTY.
- CSTTY (`segments-ref/003-S3CP/003-S3CP.asm`, `075302`-`075352`) [byte]:
  - `075304`: A := `033336`, JPL I to `035705` = **AGPAR** (empty allowed). The text at `033336` is
    `ID` + `TERMINAL NUMBER: ` - an `I` number, radix `D` (decimal).
  - empty (`075306`): the own terminal (`075334`). A value: `075310` LOGPH `010376` (the datafield);
    none: `075406`, the error. Then `075320`-`075332`: not the own terminal and not SYSTEM -> MON 64
    error 25.
  - `075341`: A := `032040` (`ID` + `TERMINAL TYPE: `), JPL I to `035720` = **GPAR** (no empty test: no
    digits gives 0, `GPAR.md` section 4).
  - The terminal number is checked before the type is read.
- How AGPAR/GPAR read (`command-processor/S3CP-PARSER/GPAR.md` section 3, [byte]):
  1. one character is read: a space or a comma is the separator; CR asks the question; anything else
     reads again from the line's start;
  2. further **spaces** are passed over (SCAB); a comma there is not part of the separator;
  3. AGPAR: a comma or CR there is the empty parameter, and that comma is left for the next
     parameter, where it is the separator;
  4. a number ends at a space, comma or CR (after an optional `B`/`D`), else ILLEGAL PARAMETER.

So, derived from the code before the run:

| Line | Terminal number | Type |
|---|---|---|
| `SET-TERMINAL-TYPE,,103` | sep `,`; then `,` = empty | sep `,`; `103` |
| `SET-TERMINAL-TYPE ,,103` | sep ` `; then `,` = empty | sep `,`; then `,` = no digits = 0 |
| `SET-TERMINAL-TYPE ,103` | sep ` `; then `,` = empty | sep `,`; `103` |
| `SET-TERMINAL-TYPE,103` | sep `,`; `103` | (no such terminal: refused first) |
| `SET-TERMINAL-TYPE 103` | sep ` `; `103` | (refused first) |

## 3. Measured on lane 2

SINTRAN III VSX/500 L on nd100x, a private copy of the pack (`tools/image/lane2-commands.sh`, base
`~/repos/nd100x/ND5000.IMG` copied, out directory under `/tmp/stt`, removed afterwards). User LANE2 on
terminal 1 (WHO-IS-ON: `===>      1  LANE2`). Before each form `SET-TERMINAL-TYPE ,,7` was typed as the
reset (which itself set 0, as the table shows), then GET-TERMINAL-TYPE with a bare RETURN to its
TERMINAL NUMBER: question, then the form, then a bare RETURN (answers a question if one came, an empty
command line if not), then GET-TERMINAL-TYPE again.

| Typed | What SINTRAN printed | GET-TERMINAL-TYPE after |
|---|---|---|
| `SET-TERMINAL-TYPE ,,7` (the reset) | empty line | `TERMINAL TYPE:       0` |
| `SET-TERMINAL-TYPE,,103` | empty line | `TERMINAL TYPE:     103` |
| `SET-TERMINAL-TYPE ,,103` | empty line | `TERMINAL TYPE:       0` |
| `SET-TERMINAL-TYPE ,103` | empty line | `TERMINAL TYPE:     103` |
| `SET-TERMINAL-TYPE,103` | `ILLEGAL PARAMETER`, no empty line, no question | `TERMINAL TYPE:       0` |
| `SET-TERMINAL-TYPE 1,103` | empty line | `TERMINAL TYPE:     103` |
| `SET-TERMINAL-TYPE 103` | `ILLEGAL PARAMETER`, no empty line, no question | `TERMINAL TYPE:       0` |
| `SET-TERMINAL-TYPE`, RETURN to `TERMINAL NUMBER:`, `103` to `TERMINAL TYPE:` | empty line | `TERMINAL TYPE:     103` |

Every row is what section 2 derived from the code. The ILLEGAL PARAMETER of `,103` and `103` is the
form SINTRAN prints for a number that is no terminal (no empty lines; `sintran-command-lines-2026-12-02.md`
row SET-TERMINAL-TYPE).

## 4. The rule

After the command name SINTRAN takes **one** space or comma as the separator, then skips spaces. A comma
found there means "terminal number left out" (the own terminal) and is also the separator before the
type. So for the own terminal:

- `SET-TERMINAL-TYPE,,103` (the manual's form) and `SET-TERMINAL-TYPE ,103` are the same and correct;
- `SET-TERMINAL-TYPE ,,103` sets 0 - wrong;
- `SET-TERMINAL-TYPE,103` and `SET-TERMINAL-TYPE 103` name terminal 103 - wrong.

## 5. What was changed

- ndmonlib: `mon_command_line.c` `check_terminal` now checks the terminal number (as LOGPH does) before
  TERMINAL TYPE: is asked; before, `SET-TERMINAL-TYPE,103` and `SET-TERMINAL-TYPE 103` asked the type
  (test `command_line`: the eight forms above, 2 failed before the change). The shell helper
  `mon_shell_set_terminal_type` (used only when a front end runs without ndmonlib's command layer) does
  not follow the rule: ndmonlib BUGS M101.
- nd100x `tests/test_shell.c` used `SET-TERMINAL-TYPE ,,93`; now `,93`.
- nd500x `docs/SINTRAN-SHELL-SPEC.md` quoted the manual's example as ` ,,53`; now `,,53` with the
  measured rule.
- The ` ,53`, ` ,103`, ` ,6` forms in this repository's docs, `tools/oracle/planc100-oracle.sh`,
  `tests/screen/gate.sh`, nd100x `tests/test_shell_commands.py` and nd500x `test/shell_commands.cmake`
  are correct by this measurement and were left as they are.

ndmonlib's S3CP port (`mon_s3cp.c` `s3cp_gpar`) follows GPAR.md as read, but the SET-TERMINAL-TYPE row
does not call it: it cuts the line with its own field splitter, which gives the same result for every
form measured here.
