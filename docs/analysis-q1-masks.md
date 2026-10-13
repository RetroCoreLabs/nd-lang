# Analysis Q1: why the real compiler leaves out `AND 377B` (BUGS.md C8)

**Next:** the owner picks option A to E below.

Written 2026-10-13 from the report of an analysis card. The card changed no compiler code. It
added probes `tests/oracle/be/MK01` to `MK07` (`.PLNC`, `.diag`, `.out`). The `.out` files hold
what the real PLANC-500 G programs printed.

## The question

The real PLANC-500 G leaves out an `AND 377B` instruction that ours writes in nine places:
CHAT 6 (2 in front of a CASE jump at 2146B and 2774B, 3 behind the out-value of the BYTE routine
`MON1` at 4740B, 37137B, 37511B, 1 before `CALL MON2` at 6215B), and CHATMON (3102B), CHATUI
(6060B), TESTUI (6310B), one each.

## Result in one paragraph

As far as it can be shown, the mask is dead code in all nine places. The real compiler skips it
because it trusts the declared type, and the manual says nothing about it either way. When a
value does not fit its type the real program goes wrong, and ours follows the manual. No sign
of an OCR error or a manual error was found, and no chat program was shown to go wrong without
the mask.

## 1. Manual source and what was opened

- Text: `Reference-Manuals/ND-60.117.5 EN PLANC Reference Manual.md` in the NDInsight
  repository (read only).
- Scan: the OCR pdf of the same manual; PDF page 138 (printed page 91) was rendered and read as
  an image.
- Section 5.1 (assignment operators), exact sentence: "...appropriate conversion will take
  place prior to evaluation of the assignment operator, provided the receiving data-element is
  large enough to contain the value to be stored. If not, truncation will occur and no runtime
  error indication will be given."
- Section 6.3 (CASE): the expression must be "integers ranging between 0 and 255". An invalid
  value skips the CASE or takes the ELSE.
- Section 3.11.1: "no checks will be carried out other than those provided by the hardware".
- OCR check: the 5.1 paragraph matches the page image word for word. Sections 6.3 and the
  out-value text were compared only with the PDF text layer, which is the same OCR, so those
  two are not checked against the picture.
- The manual never mentions registers, clean out-values or call arguments. Our mask is our own
  conclusion from 5.1.

## 2. Measured results

"Real" is PLANC-500 G with the real linker; "ours" is a Debug build with `nd500-as -L` and
`ndlink`; both run under nd500x.

| Probe | Shape | Value fits? | Real | Ours (= manual) |
|---|---|---|---|---|
| MK01 | `x-16960 =: sel; CASE sel` | yes | 10 12 112 99 99 | same |
| MK02 | selector 257 | no | `11`, then a jump to address 0 and a stop | 11 11 7 |
| MK03 | BYTE routine returns `dev+1` | yes | 65 201 | same |
| MK04 | `rd(300)` | no | 301 45 45 | 45 45 45 |
| MK05 | `carriageRet =: b; b m2(1)`, value 13 | yes | 13 | same |
| MK06 | same, value 300 | no | 300 | 44 |
| MK07 | the real library `MON1(1)` read three times, input `A`, `\301`, line end | n/a | 65 193 13 | 65 193 13 |

- Ours writes `w1 and $255` in MK01, MK03, MK05, MK07, and the real listing for MK03 has none.
  Not checked for MK02, MK04, MK06.
- Earlier probes CS09, BE40, NW01, TS05 show the same pattern.
- MK07: the real library `MON1` returned a clean byte (193 for the top-bit byte, no sign
  extension). Only three bytes were tested. The real `MON1` code was not read (an `nd500-dis`
  call on the DOM printed no instructions), so why it is clean is not verified.

## 3. The five explanations the owner named

| Explanation | Verdict |
|---|---|
| We misread the manual | 5.1 covers stores. Cutting at an out-value or an argument is our extension, which the manual does not forbid. |
| OCR error | None in 5.1. 6.3 and the out-value text are not compared with the picture. |
| The manual is wrong | Rejected: the manual describes the safe behaviour, and the real program is the one that deviates. |
| A real compiler rule the manual leaves out | Likely design: it trusts the declared type; nothing is lost when values fit. No document says so. |
| A real compiler bug | It deviates from the manual only when a program breaks its own type. The CASE compares one byte and jumps with the whole register (CS09, MK02). Whether the authors count that as a bug is not known. |

## 4. Conclusion per place

- **CASE at 2146B and 2774B:** `code` is at least `XRXXX` and the CASE lists offsets up to 12,
  so the value fits and the mask is dead. It matters only if `code` is 256 or more above the
  base. The range of `code` over all callers of `showStatus` was not checked.
- **`MON1` at 4740B, 37137B, 37511B, and CHATMON 3102B, CHATUI 6060B, TESTUI 6310B:** the real
  `MON1` gives a clean byte, so the mask is dead. At 4740B the next statement `c AND parityMask`
  cuts anyway.
- **`CALL MON2` at 6215B:** `carriageRet` is 13, so the mask is dead (MK05). It matters only if
  the program puts a value above 255 there.

## 5. Options (recommended first)

- **A. Keep the mask; keep the nine places as written differences.** Cost: none. Ours is
  always right by the manual; CHAT never matches byte for byte (nine four-byte instructions off).
  Proof: MK02, MK04, MK06 (real wrong, ours right) against MK01, MK03, MK05, MK07 (same output).
- **B. Drop the mask where the value is known to fit, keep it elsewhere.** Cost: a range pass
  and tests. Matches the real bytes in the nine places. Trusting the BYTE out-value of `MON1`
  (a routine we did not compile) rests on the type alone. That needs the owner's decision.
- **C. Copy the real compiler everywhere (no mask).** Cost: small. Ours would compute 301 and
  jump wild, against the manual. Not recommended.
- **D. Cut in the RETURN of a narrow routine instead of at the caller.** Cost: moderate. Fixes
  at most the three `MON1` places in CHAT, none of the CASE places and not the CALL place. The
  real `MON1` is not ours to change.
- **E. Search the other PLANC manuals** (`ND-860117-6`, `ND-20034-1`) for a sentence on
  register contents. Not done.

## 6. Not done

The real `MON1` code in PLANC-LIB was not read. Section 6.3 and section 7 were not compared with
the page picture. The range of `code` over all callers was not checked. The chat listings were
not re-read; the nine places come from `docs/be-nd500/byte-differences.md` (11.6, 12.5, 13.5,
14.6) and `BUGS.md` C8.

## 7. Decision

The owner decided (2026-10-13) to copy the real compiler: ours writes no `AND 377B` in the three shapes, also where
the value does not fit (MK02, MK04, MK06 print what the real programs print). The differences from the manual (5.1
truncation, 6.3 CASE range) are written in `docs/be-nd500/byte-differences.md` section 24. Options B and C above are
replaced by this.
