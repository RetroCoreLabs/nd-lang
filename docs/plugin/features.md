# What works where

The full table, with what each line was measured on and which test checks it, is
[docs/editor-features.md](../editor-features.md). A feature counts there only when a test checks a correct answer
on a real file. This page is a short view of it.

| Feature | NPL | PLANC | MAC | MAC listing | ND-100 asm | ND-500 asm | ND C |
|---|---|---|---|---|---|---|---|
| Colours | yes (2 known wrong) | yes | yes | yes | yes | yes | VS Code's own |
| Errors while typing | yes | yes | yes | no | yes | yes | on save |
| Hover | yes | yes | yes | yes | yes | yes | no |
| Completion | yes | yes | yes | no | yes | yes | no |
| Parameter hint | no | yes | no | no | no | no | no |
| Go to definition | yes | yes | in the file | in the file | labels | labels | no |
| Find references | open file | open file | in the file | in the file | labels | labels | no |
| Outline | yes | yes | yes | yes | labels | labels | no |
| Rename | open file | open file | in the file | no (made by the assembler) | labels | labels | no |
| Workspace symbol search | no | no | no | no | no | no | no |
| Folding | VS Code's indent folding in all | | | | | | |
| Semantic colours | yes | yes | no | no | no | no | no |
| Formatting | no | yes (indent, line ends) | no | no | no | no | no |
| Quick fixes | yes (2) | no | no | no | no | no | no |

## Per machine

The editor features do not depend on the machine the program will run on. For PLANC the setting `planc.target`
(500 or 100) decides which messages and lint rules you see (see [Errors and lint rules](errors-and-lint.md)).
Running and debugging on the PC, the ND-500 and the ND-100 are in
[vscode-npl/README.md](../../vscode-npl/README.md#commands).

## Not yet checked inside VS Code

The tests start the language servers and the extension's own code without VS Code. No test runs the features
inside a running VS Code.
