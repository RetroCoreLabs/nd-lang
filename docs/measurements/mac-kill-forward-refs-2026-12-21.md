# MAC: `)KILL` of a name that still has forward references (2026-12-21)

Measured on the real MAC (FMAC-1408D) on the ND-100 oracle: `ORACLE_MAC=2 tools/oracle/npl-oracle.sh --batch`, each text
assembled with `)9ASSM NAME:MAC,,"NAME:BRF"`, all with 0 diagnostics. Every text ends with `%`, `)LINE`, `%` as the real
NPL-1896D writes it (without that end the real MAC stops with `I/O-ERROR NO SUCH PAGE`). Found through NPL probe FE08
(`tests/npl/probes/FE08.mac`).

## The rule

- Each `)KILL NAME` of a name that is still undefined drops the **newest** forward reference to it. That word keeps its
  placeholder and never gets an `AFR`.
- The older references stay with the **name**. The next definition of the same name writes their `AFR` groups, newest
  first, together with any reference made after the `)KILL`.
- A second `)KILL` drops the next newest reference.
- A definition of another name fills nothing. References to another undefined name are not touched.
- With one reference (`tests/npl/probes/KP06.mac`) one `)KILL` leaves nothing, which is what mac did before for every count.

## Probes (groups of the real BRF; `JMP QX` before QX is known is `123777 - pc`)

| Text (CC at 0) | Real BRF after `BEG` |
|---|---|
| FE08: `JMP QX`, `SAA 1`, `JMP QX`, `)FILL`, `)KILL QX`, `AA=*`, `SAA 1`, `QX=*`, `SAA 2`, `EXIT` | LF 123777, LF 170401, LF 123775, LF 170401, **AFR 000005 000001**, LF 170402, LF 146142 |
| one `JMP QX`, `SAA 1`, `)KILL QX`, `QX=*` | LF 123777, LF 170401, LF 170402, LF 146142 (no AFR) |
| `JMP QX`, `SAA 1`, `JMP QX`, no `)KILL`, `QX=*` | ..., AFR 000004 000003, AFR 000004 000001, ... |
| `JMP QX` x3 (pc 0, 2, 3), `)KILL QX`, `QX=*` | ..., AFR 000005 000003, AFR 000005 000001, ... |
| `JMP QX` x4 (pc 0, 2, 3, 4), `)KILL QX`, `QX=*` | ..., AFR 000006 000004, AFR 000006 000003, AFR 000006 000001, ... |
| `JMP QX` x2, `)KILL QX`, `)KILL QX`, `QX=*` | no AFR |
| `JMP QX` x2, `)KILL QX`, `JMP QX` (pc 3), `SAA 3`, `QX=*` | ..., AFR 000006 000004, AFR 000006 000001, ... |
| `JMP QX` x2, `)KILL QX`, `QY=*` | no AFR |
| `JMP QX` x2, no definition after `)KILL QX` | no AFR, no diagnostic |
| `JMP QX`, `JMP QX`, `JMP QZ`, `)KILL QX`, `QX=*`, `QZ=*` | ..., AFR 000004 000001, LF, AFR 000005 000003, ... |
| data words `QX`, `SAA 1`, `QX`, `)KILL QX`, `QX=*` | LR 000000, LF 170401, LR 000000, AFR 000004 000001, ... |

The exact bytes of the files are in `src/mac/tests/test_mac.c`, test [34].

GUESS, NOT VALIDATED: the real MAC keeps a name's forward references as a list with the newest at the head, and `)KILL`
removes the head and the symbol but not the rest of the list. Only the behaviour above is measured; the mechanism inside
MAC was not read.

Not measured: `)KILL` of a name that is used in a literal `(NAME` before it is defined, and an argument instruction
(`SAA NAME`) before the name is defined.

## In mac

`cmd_kill` (`src/mac/src/mac_cmd.c`) drops the newest fixup of the name's chain and keeps the rest by name with no symbol;
`sym_intern` (`src/mac/src/mac_symtab.c`) gives such a chain to the next symbol of that name. Before, `)KILL` threw the
whole chain away.
