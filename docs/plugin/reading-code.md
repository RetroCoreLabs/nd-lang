# Reading code

How to find your way around a source. Which language has which feature is on [What works where](features.md).

## Outline

The Outline view (in the Explorer side bar) and `Ctrl+Shift+O` list the declarations of the file.

- **PLANC**: the modules and the names declared in them, each with its range.
- **NPL**: the routines (`SUBR`) and their declarations.
- **MAC and the MAC listing**: the symbols the file defines.
- **ND-100 and ND-500 assembly**: every label, each covering its lines up to the next label.

## Hover

Rest the mouse on a word.

- **PLANC**: on a name, its type and declaration, for example `INTEGER : n, total`, or
  `ROUTINE INTEGER,INTEGER : twice` for a routine. On a reserved word, a short help text; a word that only one
  machine has is marked "ND-100 PLANC only" or "ND-500 PLANC only".
- **NPL**: on a name, its type and declaration (`V - INTEGER`); on a word of the language, a help text.
- **MAC and the MAC listing**: help for commands such as `)FILL` and `)KILL`, the symbols of the file, and an octal
  word shown in decimal.
- **ND-100 and ND-500 assembly**: every instruction has a hover text.

## Go to definition

`F12`, or `Ctrl` and click, on a name goes to where it is declared. In MAC and assembly this works for the
symbols or labels of the same file only.

## Find references

`Shift+F12` lists every use of the name under the cursor.

- **PLANC and NPL**: in the open file only. Uses in an `$INCLUDE` file or in another module are not found.
- **MAC, MAC listing, assembly**: in the same file.

A standard routine of PLANC (such as `OUTPUT`) has no references.

## Rename

`F2` on a name renames every use found by *Find references*, so the same limits apply: the open file only.

A rename is refused when the new name is not a valid name, or (MAC) when it is longer than five characters or
already used in the file. In NPL a register (`A`) or a word of the language cannot be renamed.

The MAC listing cannot be renamed: it is made by the assembler, so an edit of it changes nothing.

## Code beside the source

The commands that show the MAC text, the assembly, the C code or the ND-500 listing beside the source, and the
highlighting that links each source line to its code, are described in
[vscode-npl/README.md](../../vscode-npl/README.md#commands).

## Include files

There is no link to click on an `$INCLUDE` line. The PLANC server reads included files to know their
declarations; it looks beside the source first, then in the folders of the setting `planc.includePaths`
([settings](../../vscode-npl/README.md#all-settings)). A message found inside an included file is shown on the
`$INCLUDE` line, with the file, line and column in front of its text.
