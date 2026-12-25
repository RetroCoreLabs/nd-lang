# The BRF output of `mac` (`mac -B FILE`)

Real MAC, run on the oracle lane as `)9ASSM NAME:MAC,,"NAME:BRF"`, writes the assembled MAC text as a BRF file (the format of
`src/ndtools/brf`, ND-60.066.04). `mac -B FILE` writes the same bytes. The rules below were read from **622 pairs** of MAC text and BRF
(`tests/npl/probes/NAME.mac` and `NAME.brf`; the objects come from `tools/npl/object-check.sh`, one boot of the oracle per set). All 622
are byte-equal: ctest `mac_brf` (`src/mac/tests/test_brf.c`) and `tools/npl/brf-check.sh MAC` run the comparison with no oracle.

The code is `src/mac/src/mac_brf.c`; the hooks in `emit()`, `eval_expr`, `)FILL` and the fixup code only record events, and
`mac_close_streams` writes them. TSS builds that do not use `-B` are not changed (760 of 760 `mac_unit` checks).

## The file

- 127 bytes `000` (blank tape), then `BEG` (`017`). There is no `END`, no checksum and no `EOF` after the words: the file ends at the
  last group, because the text ended with `)LINE` and the real MAC left the unit open. (The REF and ENTR groups of the unit would come
  with the END; none is in the files.)
- A text with no line at all (the two probes whose NPL compile ended in END OF FILE and wrote nothing) is `BEG`, `END`, the checksum
  `177740` (two's complement of 017 + 021), 127 bytes `000`, `EOF` (`023`) and 127 bytes `000`: 386 bytes.
- A text whose lines assemble to no word (only `)FILL`, `)KILL`, comments, or a skipped `"` region) is `BEG` alone.

## Words

Positions count from 1 in the object: the first word of the unit is 1 (BD 5 of `docs/be-nd100/brf-decoded.md`: "LR W1 loads L + W1 - 1").

| What | Group |
|---|---|
| a word that is a constant, an instruction, or a P-relative displacement to a place already known | `LF word` |
| a word whose value is one label added (`V`, `LDA I (V`: the cell holds V) | `LR value+1` |
| a word whose value is one undefined name added, constant part c (`L2`, `(NOTDE+2`) | `LR c`, and an `AFR` when the name is defined later |
| a word whose value is an address term added to another (`G+H`) or subtracted (a minus without a plus) | `INHB`, no word, and the references to a literal cell like that get no `AFR` |
| an address term minus another (`F2-F1`) | absolute: `LF` |
| the location counter is set to a plain number (`N/`), also when no word follows | `SFL N` at once; from there the object counts places as the addresses themselves (real MAC, tests/mac/origin MO01..MO17, 2026-12-25) |
| the location counter is set by `*N/` or to a symbol's value (`V/`), also when no word follows and also to the place it is at | `SRL N+1` at once, in the area of that address (MO01..MO17) |
| a word at a place other than the one after the last word (the cell of an unresolved literal) | an `SRL` first |

The relocation class of an expression is the net count of address terms: a defined label counts, an undefined name counts, a constant
does not; added is +1, subtracted -1. Net 0 is absolute, net 1 is relocatable (`LR`; with the +1 for a defined label, without it
when the one term is undefined), anything else is `INHB`.

## Forward references: `AFR W1 W2`

`AFR` adds W1 to the word that was loaded at position W2. The word keeps a placeholder until then.

- A P-relative reference to a name not known yet (`JMP ,0002`, `JAF ,0001`, a literal cell) is stored as the opcode (and mode bits)
  plus `-(pc+1)` as a 16 bit number, added to the whole word and not masked into the displacement byte (`ORA (17` at 0 is `ORA` 074000 + 177777 = 073777,
  and the `AFR` brings the displacement back to 1). `AFR (target+1) (pc+1)` is written when the name is defined, at that point of the stream, between the
  words that are stored by then and the ones after. A name that is never defined has the placeholder and no `AFR`.
- A literal `(EXPR` is a cell placed at `)FILL`; an instruction that addresses it is stored with the placeholder, and after the cell's
  word comes one `AFR (cell+1) (pc+1)` for each instruction that refers to it, in the order they were written. The cell is `LF`, `LR`
  or `LR c` by the class of its expression.
- A literal used as a data word (`(5` on a line of its own) is stored as `LR 0` and gets an `AFR (cell+1) (position)` after the cell.
- A data word that names a label not defined yet (`L2` before `L2=*`) is `LR 0` (the constant part) and gets `AFR (label+1) (position)` when
  the label is defined.

## A number after a memory reference instruction

`LDA 5` at 0 is displacement 4, `STA 5; LDA 6` are both 4: the number is an address and the displacement is `n - pc - 1`. TSS builds
(no `-B`) keep the old rule that the number is the displacement.

## Not known (no probe has it)

- A forward reference in an argument instruction (`SAA NAME` before NAME is defined): mac keeps its old fixup and no group is written for it.
- An address operand with `,B` or `,X` mode, a number with `,B`/`,X`, a `SRL` past the end, more than one `)9ASSM`, `)MCDEF` output,
  floating constants, packed text: they go through the same events but none of them is in the 622 objects.
- Anything after `)LINE`, the END, REF and ENTR groups (the real files end before them), a second unit.
- What the real MAC does with a symbol that is both a label and used as a constant in one expression.
