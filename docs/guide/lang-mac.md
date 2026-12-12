# MAC - user guide

MAC is the assembler of the ND-100 under SINTRAN III and the language the NPL compiler writes. `mac` in this
repository assembles it into the same BRF objects as the real MAC (622 of 622, README "Status") and also writes boot
tapes, listings and source maps for the debugger ([mac](tool-mac.md)).

There is no MAC language reference in this repository. The manual is ND-60.096.01 (the MAC manual), which is not here.
What is described below is only what the NPL tutorial and the examples of this guide show; each line names where.

## What a MAC text looks like

`npl` made this from `SUBR S` / `INTEGER V` / `S: A:=5; V:=A` / `*MON 0` / `RBUS` (run 2026-12-12):

```text

V=*;0
              S=*
SAA           5
LDA           V
MON 0
)FILL
)KILL V
%
)LINE
%
```

| Text | What it is | Where described |
|---|---|---|
| `V=*;0` | `V` gets the address the assembler is at (`*`), and `;0` puts a word 0 there | NPL tutorial chapter 1 |
| `S=*` | the label S: the address of the next word | NPL tutorial chapter 1 |
| `SAA 5`, `LDA V` | ND-100 instructions: set A to 5, load A from V | NPL tutorial chapter 1 |
| `MON 0` | the monitor call instruction, call 0 | the words in the listing below; what each call does: [tutorial chapter 18](../tutorial/18-monitor-calls.md) |
| `)FILL` | an assembler command about literals | NPL tutorial chapter 1 |
| `)KILL V` | forget the name V (it belonged to the routine) | NPL tutorial chapter 1 |
| `%` | a comment to the end of the line | the colouring rule `comment.line.percentage.mac` in `vscode-npl/syntaxes/mac.tmLanguage.json` |
| numbers | octal | NPL tutorial "Three things to know" |

`mac -L` shows the words each line became:

```text
s.mac:4          000001  170405       SAA    5
s.mac:5          000002  044376       LDA    V
s.mac:6          000003  153000       MON    0
```

## Assemble it

```bash
mac -B S.BRF s.mac               # BRF object, as the real MAC
mac -b s.bpun -e S s.mac         # boot tape starting at S, for nd100x --boot=bpun
```

All options: [mac](tool-mac.md). A boot tape runs on a bare nd100x with no SINTRAN under it; see [mac](tool-mac.md),
"Running what it makes".

## In the editor

VS Code colours MAC (`.mac`) and MAC listings (`.lst`), shows errors from our `mac` while you type, and has outline,
go to definition, find references and rename inside one file ([editor-features.md](../editor-features.md)).
`mac --grammar` prints the permanent symbols and `)` commands the colouring is made from.

## MAC inside NPL

A `*` line or an `@MAC` ... `@` block in NPL is copied into the MAC text unchecked:
[NPL tutorial chapter 12](../tutorial-npl/12-mac-inside-npl.md).

## Evidence

- The BRF format `mac -B` writes, measured against the real MAC: [npl/brf-output.md](../npl/brf-output.md).
- The test pairs (MAC text and the real MAC's BRF): `tests/npl/probes`, checked by the test `mac_brf`.
