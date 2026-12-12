# Errors and lint rules

## How messages show

While you type, the source is checked and every message shows as a wavy line under the place and in the
Problems panel (`Ctrl+Shift+M`). This works for NPL, PLANC, MAC, and ND-100 and ND-500 assembly. For ND C the
messages come when the file is saved or a view beside it is opened. More on the Problems panel:
[vscode-npl/README.md](../../vscode-npl/README.md#questions-and-problems).

[PICTURE: a PLANC file with a wavy line and the Problems panel open]

- **PLANC**: the messages are exactly the ones `planc --lint` prints for the file. An error is red, a lint
  rule is a yellow warning. Each has a code:
  - `C` and three digits: a message with the text of the real PLANC compiler;
  - `F` and four digits: a message of our front end that the real compiler does not have;
  - `L` and three digits: a lint rule (below). Always a warning.
- **NPL**: a plain text with the real compiler's own text in brackets, and a code such as `NPL002`.
- **MAC**: our MAC assembler's errors, and names still undefined at the end. The real MAC says only at the end of
  the source that a name is undefined; the editor marks the line where it is first used.
- **ND-100 and ND-500 assembly**: the messages of `nd100-as` and `nd500-as`, which must be installed (on
  Windows inside WSL; settings `ndlang.c.nd100.assembler` and `ndlang.c.nd500.assembler`).

The machine PLANC is checked for is the setting `planc.target` (500 or 100). It sets what `$TARGET-MACHINE`
gives, so the parts of a source written for the other machine are checked too. Changing it restarts the check.

## Why the editor shows more errors than the compiler

The real PLANC-500 compiler stops reporting after the fourth `ILLEGAL CHARACTER` in a row; our `planc` compiler
does the same. The editor shows every one of them, so you can fix them all at once.

## Quick fixes

NPL only. When a quick fix exists the light bulb shows; `Ctrl+.` opens the menu and this extension's fix is the
first entry. There are two:

- `NPL002` (unknown name): "Declare 'NAME' as INTEGER in this routine" puts a line `INTEGER NAME` right after the
  `SUBR` line. Not offered when the name is a jump target (`GO`, `CALL`), is followed by `(`, or is not a plain
  name.
- `NPL010` (`ELSE`, `FI` or `OD` that closes nothing): removes the line, but only when the line holds nothing else
  (a `%` comment may follow).

PLANC, MAC and assembly have no quick fixes.

## The PLANC lint rules

The full text of each rule and what it rests on is in [docs/tools/lint-rules.md](../tools/lint-rules.md).

| Code | Warns about |
|---|---|
| `L001` | a comment with one of the slang words `wedge`, `wedged`, `wedges`, `hosed`, `borked`, `clobbered`, `munged` |
| `L002` | `OUTPUT(dev, 'An', 'text')` or `'ALn'` with `n` shorter than the string: only the first `n` characters print |
| `L003` | `OUTPUT(dev, 'ALn', 'text$')` with `n` longer than a string that ends in `$`: the fill blanks print at the start of the next line |
| `L004` | ND-100 only: two exported names of the file that the BRF loader sees as one name (cut to 7 characters) |
| `L005` | ND-100 only: the same as `L004` for two names in two different files of one `planc --lint` run. The editor checks one file at a time, so it does not show `L005`; run `planc --lint` on the files together |
| `L006` | an `IMPORT` whose type is not the type of the matching `EXPORT` in the same file. Neither the compiler nor the loader checks this |
| `L007` | ND-100 only: the same as `L006` when the `EXPORT` is in another file of one `planc --lint` run. The editor checks one file at a time, so it does not show `L007`; run `planc --lint` on the files together |

`L004`, `L005` and `L007` show only when the target is 100 (`planc.target` in the editor, `--target 100` for `planc --lint`).

## Turning a lint rule off

There is no way to turn a single lint rule off today: the extension has no setting for it, and `planc --lint`
has no option or comment form for it.
