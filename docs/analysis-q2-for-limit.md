# Analysis Q2: the limit of a FOR (BUGS.md C15)

**Next:** the owner picks option A, B, C or D below; option A is one card in `src/fe/lower.c`.

Written 2026-10-13 from the report of an analysis card. The card ran probe `FR10` (new) and
the earlier probe `FR06`. It changed no compiler code.

## The question

Probe `be/FR06`: the real compilers print `1 1 1 4`, the manual's rule gives `3 5 4 4`, ours
prints `1 5 4 4`. Both real compilers (PLANC-500 G and PLANC-100 F) read a FOR limit that is a
plain data-element again every round. The manual says the limit is worked out once.

## The manual text

Source: ND-60.117.5, the OCR text in the NDInsight repository, and the scanned PDF of the same
manual (page 162 of the PDF, printed page 115, drawn as an image and read). The image, the PDF
text layer and the OCR text agree word for word, so there is no OCR fault in these sentences.
The later manual ND-860117-6 was also read; it says nothing about when a limit is worked out.

In our words (the manual's own wording is at the places named; rule rows S-025 and S-026 of
`docs/spec/expressions-statements.md`):

1. A run-time expression in the FOR list is worked out once, when the loop starts; changing a
   name used in it while the loop runs does not change how the loop runs (ND-60.117.5 printed
   page 115, RM 7147).
2. The two bounds of an implied range that need run-time work are worked out when the loop
   starts, and the manual says the same holds for explicit data-elements (ND-60.117.5 printed
   page 115, RM 7149).

No sentence in either manual says that a limit may change during the loop or is evaluated each
time. The language has no STEP, so there is no STEP case.

## What the real compilers do (probe FR10, 15 loops)

Each loop has a body that changes what the limit reads. By the manual every loop runs 3
times, except loop 14, which should run 5.

- Real PLANC-500 G and real PLANC-100 F both print `1 3 3 3 8 3 3 3 3 1 3 1 3 5 1`.
- Ours prints `1 3 3 3 8 3 1 3 3 1 3 1 3 5 1`. Only loop 7 differs.
- The two real compilers agree on all 15 loops.

| Kind of limit | Real compilers |
|---|---|
| Plain variable, global or local | read again every round (loops 1, 5, 10, 13, 14, 15, 16) |
| Constant | once |
| Operation such as `n+0` | once |
| Function result | once |
| Record component `r.c` | once |
| Array element, constant or variable index | once |

For a plain variable the body can make it smaller, make it larger, or change it through a
call. The rule also holds for a range inside a list and for the lower bound of a REVERSE
range.

Not tested: pointer control variables, enumeration limits that are variables, a limit reached
through a pointer, a reference parameter. `FR06` (INTEGER2 and byte-range limits) was run on
the ND-500 only, not on the ND-100.

## New defect found by the card (ours is wrong, whatever option is chosen)

Ours reads a record component limit again every round (FR10 loop 7: real 3, ours 1). That is
wrong against the manual AND against both real compilers. Why `for_keeps` in
`src/fe/lower.c` lets a component through is not looked at. Entered in `BUGS.md` as C18.

## The five explanations the owner named

- **We misread the manual:** weak. A lone variable could be read as "not an expression", but
  sentence 2 names explicit data-elements as worked out at initialisation. The real compilers
  also copy a record component and an array element, which are data-elements too, so that
  reading does not explain the rule.
- **OCR error in the manual text:** ruled out for these sentences (image, PDF layer and OCR agree).
- **The manual is wrong:** possible. Two separately built compilers behave the same, and
  nothing in the PLANC manuals in the NDInsight repository contradicts them. No statement from
  the authors was found.
- **A compiler rule the manual leaves out:** fits the data. `W LOOPI i,n` takes the variable's
  address directly, so no copy is needed, while anything computed goes into a temporary. Not
  every loop's copy instructions were traced.
- **A compiler bug:** cannot be told apart from the previous one from outside. No compiler
  source or release note exists here.

## Options

- **A. The real rule becomes the rule and ours follows it everywhere (recommended).** Write the
  rule and the table into C15. In the code, a plain variable limit of any size is read every
  round; a component, array element, call or operation is copied once. Cost: one card in
  `src/fe/lower.c`, gated by unit, `bytes_nd500`, `domains_nd500`, `e2e_nd500`. Effect on the
  byte test (expected, not measured): `FR06` goes from 10 differing places (P47B, P211B, P221B,
  P237B, P332B, P352B, P406B, P420B, P475B, P531B) to a match and `FR10` becomes a match; no
  matching probe should change, because ours already writes `W LOOPI i,n` for a same-size
  variable; the chat programs should not change.
- **B. Follow the manual:** copy every limit unless the body provably leaves it alone. Effect:
  14 probes in `tests/oracle/be` (18 across `tests/oracle*`) have a bare name as limit and lose
  their real-byte match. 227 chat source lines match the text pattern `FOR x IN a:name` (a text
  count; some names may be constants). Ours would run differently from the real compiler
  exactly where a body changes its own limit. Not recommended.
- **C. Leave it as it is.** `FR06` stays open at 10 places, loop 7 stays wrong, C15 stays
  without a rule.
- **D. Look for more evidence first** (a release note or a compiler listing). None is in the
  NDInsight PLANC manuals searched, and it would not change A, B or C.

## Files

`tests/oracle/be/FR10.PLNC`, `FR10.out`, `FR10.diag`. FR10 is in no gate list yet: adding it
to `bytes_nd500` or `e2e_nd500` would fail on loop 7 until option A is done.
