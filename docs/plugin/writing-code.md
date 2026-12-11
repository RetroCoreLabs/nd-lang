# Writing code

What the editor does for you while you type. Which language has which feature is on [What works where](features.md).

## Colours

Every language of the extension has its own colouring: NPL, PLANC, MAC, the MAC listing, ND-100 assembly and ND-500
assembly. ND C uses VS Code's own C colouring.

NPL and PLANC also get colours from the language server (semantic colouring), so a name is coloured by what it is,
not only by how it looks. In NPL a register in `A:=V` is coloured apart from the name `V`.

Known gap: two NPL test files have a number coloured wrong (listed in
[vscode-npl/README.md](../../vscode-npl/README.md#known-limits-of-the-npl-colouring)).

## Completion

Press `Ctrl+Space` (VS Code's usual key) for a list of words that fit.

- **PLANC**: the reserved words, and every name declared before the place you are typing, in the module, routine or
  program you are in. Names declared later in the file, and names local to another routine, are not offered.
  After a record and a `.` only the components of that record are offered, also for a record pointer, an
  element of an array of records (`shelf(i).`) and a record inside a record (`b1.bought.`). Inside a `USING`
  block the components of each item are offered, each once.
  Not handled: blanks around the `.`, or a call or `IND(p)` in front of it - the list is then empty.
- **NPL**: the words of the language and the names of the file.
- **MAC**: the commands, the permanent symbols and the symbols of the file.
- **ND-100 and ND-500 assembly**: the assembler's words and the labels of the file.

There is no completion in the MAC listing or in ND C.

## The parameter hint (signature help)

PLANC only. Type `(` after the name of a routine declared in your source, and the editor shows the declaration
of that routine and which parameter you are at. A `,` moves to the next one. In a call inside a call, the inner
call is shown while you are inside its brackets.

Limits: standard routines such as `OUTPUT` get no hint; the parameters are shown as one label, not one by one.

## Formatting

PLANC only. Use VS Code's *Format Document*. It changes only two things:

- the blanks at the start of each line: two per level of nesting. A routine body is one step in, a module body is
  not. `IF`, `CASE`, `RECORD`, `DO` and `USING` open a level; `ELSE`, `ELSIF`, `INCASE`, `EXITFOR`, `EXITWHILE`
  and the `END` words go one step out;
- blanks at the end of lines are removed.

Left as they are: a line after a line with `&`, `$` lines, macro bodies, lines with a tab in them, and lines that
would become 150 characters or longer. A file with a bad token, or with block words that do not pair up, is not
changed at all.

The layout was taken from the PLANC tutorial programs and the examples in chapter 7 of the reference manual. 225
of the 227 tutorial programs are already in this layout.

## Folding

No language server here answers a folding request. VS Code folds by indentation in all the ND languages; that is VS
Code's own folding, not measured by these tests.

## Snippets

The extension has no snippets.
