# MAC and NPL: a name that is never defined (2026-12-21)

Measured on the real MAC (FMAC-1408D) and the real NPL-1896D on the ND-100 oracle lane. Hand-written MAC texts went through
`ORACLE_MAC=2 tools/oracle/npl-oracle.sh --batch` (each text between `)9BEG` and `)9END )9EOF`, then
`)9ASSM NAME:MAC,,"NAME:BRF"`); NPL sources went through `ORACLE_MAC=1` (NPL, then `)9ASSM NAME:MAC,"NAME:LST",`) and
`tools/oracle/run-probes-npl.sh`. Every hand text ends with `%`, `)LINE`, `%` as NPL writes it. Found through a MAC text
from npl with `JMP L76` where `L76` was never defined.

## The rule (real MAC)

- A name used and never defined gives **no diagnostic**: `**** 000000 DIAGNOSTICS ****`, for `JMP`, `LDA`, `STA`, `JPL`,
  a data word holding the name, a literal `JPL I (L76`, and with or without `)KILL L76` after the use.
- The word keeps its forward placeholder (for `JMP` before the name is known: `123777 - pc`, as on
  `mac-kill-forward-refs-2026-12-21.md`), and no `AFR` group is ever written for it.
- Another name defined later in the same text still gets its `AFR` as usual.
- The `NAME:LST` file of `)9ASSM NAME:MAC,"NAME:LST",` holds the source lines only; it names nothing undefined.

## The rule (real NPL)

- `GO L76` inside a SUBR, with `L76` never declared: **0 ERRORS DETECTED**. NPL writes `JMP L76` and, at `RBUS`,
  `)KILL L76` (UD11, UD12).
- `CALL L76` to an undeclared name: 0 errors, `JPL I (L76`, no `)KILL` (UD14).
- `GO L76` outside every SUBR: `2 ERROR, ILL. STATEMENT` (UD13).

## Probes

| Probe | Text | Real MAC | Ours |
|---|---|---|---|
| UD11 (NPL) | `SUBR S1` / `S1: GO L76` / `RBUS` | 0 diagnostics | 0, BRF equal |
| UD12 (NPL) | the same with `A:=1` before, `A:=2` after | 0 diagnostics | 0, BRF equal |
| UD13 (NPL) | `GO L76` outside a SUBR | NPL: ILL. STATEMENT; MAC 0 | equal |
| UD14 (NPL) | `CALL L76` | 0 diagnostics | 0, BRF equal |
| UD15 (NPL `*` lines) | `JMP L76`, `SAA 1` | 0 diagnostics | **1 diagnostic**, BRF equal |
| UD16 (NPL `*` lines) | `LDA L76`, `STA L76`, `JPL L76`, `SAA 1` | 0 diagnostics | **1 diagnostic**, BRF equal |
| UD17 (NPL `*` lines) | `JMP L76`, `SAA 1`, `)KILL L76` | 0 diagnostics | 0, BRF equal |
| UD18 (NPL `*` lines) | data word `L76`, `SAA 1` | 0 diagnostics | 0, BRF equal |
| UD19 (NPL `*` lines) | `JMP L76`, `JMP L77`, `SAA 1`, `L77=*` | 0 diagnostics | **1 diagnostic**, BRF equal |

The hand MAC texts UD01-UD07 (the same forms without NPL: JMP, LDA, STA, JPL, JMP + `)KILL`, data word, one undefined and
one defined name) gave the same: 0 diagnostics on the real MAC, the same BRF from ours, and the same extra diagnostic from
ours where no `)KILL` follows. The NPL probes, their goldens and the real BRFs are in `tests/npl/probes` (UD11-UD19).

## The difference in mac: an extra message, kept on purpose

Words and BRF are equal in every case. The one difference: mac prints `ERROR: undefined operand: L76` and counts it in
`DIAGNOSTICS` (exit status 1) when a still-undefined name was the operand of an instruction and no `)KILL` dropped it.
The real MAC prints nothing.

That message is a guard, `mac_check_undefined_opcodes` (`src/mac/src/mac_api.c`, called at the end in `src/mac/src/main.c`).
It came in with two commits of the mac-c assembler (2026-07-21 "fail on undefined instructions" and 2026-07-23 "guard
undefined operands"), made for the TSS/SINTRAN build: there a renamed symbol (`SAT STR1` after STR became XTR) and an
undefined `RGDIV ST` assembled silently into a wrong word that the address dumps could not show, and the guard turned
them into a failing build. Owner decision, 2026-12-21: mac keeps this message. It is a known, deliberate difference
from the real MAC: the words and the BRF stay equal, only the message, the diagnostics count and the exit code differ.
