# 14. Working in VS Code

## What you will learn

- what the extension gives you while you type;
- how to compile, assemble and run an NPL file from the editor;
- how to debug it.

The extension is called **ND Languages** (id `retrocorelabs.nd-lang`). Its README, `vscode-npl/README.md`,
has the full list of settings. This chapter is the short version.

## While you type

- **Colouring** of NPL and of MAC text. The colours come from the compiler's own list of words, so a word is
  coloured as a register or a keyword only if the compiler calls it one.
- **Problems.** The compiler runs in a server mode (`npl --lsp`) and gives its messages as you type. They are
  the same messages as in chapter 13, with a line and a column.
- **Outline, go to definition, hover and completion.** They are answered from the names the compiler has
  entered. Remember that a name is its first five characters.

## Compile, assemble, run

Open the command palette and choose one of three commands. They work on the file in the active editor, and
it is saved first.

| Command | What it does |
|---|---|
| NPL: compile | runs `npl` on the file and writes `NAME.mac` next to it |
| NPL: assemble | compiles, then runs the MAC assembler (`mac`, built from `src/mac` in this repository and carried inside the package) and writes `NAME.bpun`, a paper-tape image (BPUN) the ND-100 emulator can load |
| NPL: run in nd100x | compiles, assembles and starts the program in the emulator `nd100x` |

If the compile step gives errors, the next step does not run. The messages go to the Problems view.

`nd100x` is not inside the extension: it is taken from the PATH, or from the setting `npl.tools.nd100x`.

## Debug

Press F5 on an NPL file. The extension compiles and assembles it, starts `nd100x` with its debugger and
connects to it. You can stop on a line of NPL, step by NPL line or by instruction, and look at the
registers.

This needs an `nd100x` built with the debugger. The Windows build of `nd100x` that we have is made without it
(`vscode-npl/README.md`), so on Windows use VS Code with Remote - WSL. The README says what else the debugger needs.

## Try it

Open `tests/npl/tutorial/ch04/T0404.npl`, run **NPL: compile**, and open the `.mac` file that appears
beside it. Is it the same as the block in chapter 4?

**Answer.** It should be. The block in chapter 4 is the file the real compiler wrote, and the test `npl_tutorial` checks
that `npl` writes the same bytes. The extension runs `npl --messages=modern`, which changes only the messages, not the
MAC text.
