# A 32-bit FOR variable, a WRITE parameter that is an element, and a whole BYTES store on the ND-100

Measured 2026-10-18 on the real PLANC-100 F, the real BRF-LINKER C01 and the real PLANC-1BANK library
(`tools/oracle/run-probes100.sh`). Evidence is the object the real compiler writes (the linker's
`LIST-BRF-CODE`), the messages, and what the program prints. Probes in `tests/oracle100` (each has
`NAME.PLNC`, `NAME.diag`, `NAME.out`; the real object is `tests/nd100-golden/NAME.BRF`): `XF01` to `XF29` (FOR and
`++`, `--`), `XW01` to `XW18` and `LS` (WRITE parameters), `XB01` to `XB24` and `XB30` to `XB33` (whole BYTES store,
the hidden words). Built from this: `src/be-nd100/emit100_long.inc` (`long_loop_step`, `long_incr`),
`src/be-nd100/emit100_back.inc`, `src/be-nd100/emit100_fill.inc`, `src/be-nd100/emit100_on.inc` (`on_take`) and
`src/fe/lower.c` (the FOR and the store into BYTES for the ND-100 layout). Ours is the real object word for word for
all the probes named below; the rest is in section 5.

## 1. FOR with a 32-bit control variable

The end of a round compares the variable with the limit BEFORE it goes one on - the loop ends when they are equal
(the 16-bit loop adds first and compares the old value, `COPY AD1 SX DA ... SKP DX EQL ST`):

    limit into L,T          SAT c ; COPY DL            c from 0 to 127
                            SAT -c ; COPY CM1 DL       below 0
                            LDD * (pair) ; COPY SD DT ; COPY SA DL      a bigger constant
                            LDD I b4 ; COPY SD DT ; COPY SA DL          a 32-bit data-element
    the variable            LDD I k4
    SKP DD EQL ST ; JMP inc ; SKP DA UEQ SL ; JMP out
    inc:  RINC DD ; RADD ADC DA                        REVERSE: SAT -1 ; RADD ST DD ; RADD ADC DA ; AAA -1
          STD I k4 ; JMP top
    out:

Probes XF01 (565-577), XF05 and XF11 (REVERSE), XF06 (99999:100002, the limit as a pair), XF10 (variable start and
limit), XF14 (`REVERSE 1:b4`), XF21, XF22 (negative bounds), XF23 (the limit 200 is a pair). The two inner jumps are a few words
long and keep no word of a list.

The start value: a constant that fits 16 bits is a 16-bit constant made 32 bits - `SAA 1 ; SAD SHR 20 ; STD I k4` - not
a pair from the list; a bigger one is a pair (XF01, XF06). The test in front of the first round is the ordinary
relation `k4 > limit` between 32-bit values (XF02, XF04, XF10); two constants have none, and `FOR k4 IN 5:3` is a
plain jump past the loop (XF13; the real compiler warns `FOR-ENDFOR LOOP WITH MAXIMUM 1 ITERATION`; the oracle does not
load a program that has a diagnostic, so no program output was recorded for it - the object is compared).

A plain 16-bit data-element as limit, counting up (XF03, XF07, XF08, XF15, XF16): the variable is counted in place and
then compared with the limit widened, the ND-500 form: `STD ... ; LDD I k4 ; RINC DD ; RADD ADC DA ; STD I k4 ; LDA I i ;
SAD SHR 20 ; COPY SD DT ; COPY SA DL ; LDD I k4 ; SKP DL GRE SA ; JMP * 4 ; SKP DA UEQ SL ; SKP DT MLST SD ; JMP top`.

A 16-bit control variable with a plain 32-bit data-element as limit (XF19): the add is made in 16 bits and the variable is
widened for the compare in 32 bits: `LDA I i ; AAA 1 ; STA I i ; SAD SHR 20 ; STD ,B t ; LDD I b4 ...`.

`++ k4` and `-- k4` as statements (XF25 to XF29): `LDD I k4 ; RINC DD ; RADD ADC DA ; STD I k4`, and down `SAT -1 ;
COPY CM1 DL ; LDD I k4 ; RADD ST DD ; RADD ADC SL DA ; STD I k4` (the pair known in A,D has no LDD). This is not the minus
one of the REVERSE loop above.

Not built, refused by name: a limit that is worked out (`FOR k4 IN 1:i + 1`, the real object is XF20), an element or a
component, REVERSE down to a 16-bit data-element.

## 2. A WRITE parameter that is an element or a component

The word (two words for 32 bits) of the new stack element is copied back with the store of an element:

| Source | Code after the call | Probe |
|---|---|---|
| `wr(ia(2))` | `LDX ,B -176 ; LDA ,X 6 ; SAX 2 ; STA ,X I ia` | XW01 |
| `wr(ia(i))` | `LDX ,B -176 ; LDA ,X 6 ; LDX I i ; STA ,X I ia` | XW02 |
| `wr(ia(i + 1))` | the index first: `LDX I i ; AAX 1 ; STX ,B t ; LDX ,B -176 ; LDA ,X 6 ; LDX ,B t ; STA ,X I ia` | XW15 |
| `wr(la(1))` | `LDX ,B -176 ; LDD ,X 6 ; SAX 2 ; STD ,X I la` | XW03 |
| `wr(la(i))` | `LDA I i ; SHA 1 ; STA ,B t ; LDX ,B -176 ; LDD ,X 6 ; LDX ,B t ; STD ,X I la` | XW04 |
| `wr(r1.ca)` | `LDX ,B -176 ; LDA ,X 6 ; LDX * ; STA ,X 0` | XW06, XW18 |
| `wr(r1.cx)` (32 bits) | `LDX ,B -176 ; LDD ,X 6 ; LDX * ; STD ,X 1` | XW05 |
| `wr(q(1))`, `q` an array parameter | `... SAX 1 ; STA ,X I ,B d` | XW17 |
| `READ WRITE` | the same, the value is passed first | XW09 |
| `wr(ia(1), ia(2))` | `... STA ,X I ia ; STA ,B -172 ; LDX ,B -176 ; LDA ,X 7 ; SAX 2 ; STA ,X I ia` | XW07, XW10 to XW13 |

**The strange word**: behind the copy-back into an element or a component, when another parameter is copied back after
it, the value is also stored into a word of the stack element (`STA ,B t`, `STD ,B t` for 32 bits) that nothing reads.
The last one has none; a plain data-element never has (XW08: `wr(i, ia(2))`). The words stay in use to the end of the
copy-back (`wr(ia(1), ia(2), ia(3))`: -172, then -171, XW11) and are free after it. `wr(i, ia(1), j)` has it behind
the element although a scalar follows (XW12); `wr(ia(1), i)` too (XW10). In `LS` (older): `STD ,B -166`.

A BYTES element as a WRITE parameter of an INTEGER (XW16): `LDA ,X 6 ; SAX 2 ; LDT * ; SBYT`; the front end refuses it
(ours says `not compiled yet`).

## 3. A value stored into a whole BYTES

The loop over the indexes (`docs/be-nd100/handler-patterns.md` 4) now with:

| Shape | Code | Probe |
|---|---|---|
| lowest index 1 or 3 | the counter starts `SAA lo ; STA ,B k` (0: `STZ ,B k`) | XB01, XB07 |
| highest index up to 127 | `SAT hi`; above: `LDT *` (a word with it) | XB11, XB12, XB02 |
| a constant -128 to 127 | `SAA c ; LDT * (base) ; SBYT` | XB10, XB14, XB15 |
| the constant 0 | `LDT * (base) ; SAA 0 ; SBYT` - the base is loaded FIRST | XB08, XB19 |
| a constant 128 and up, or below -128 | `LDA * (a word with it) ; LDT * ; SBYT` | XB05, XB09, XB13, XB23 |
| a 32-bit data-element | `COPY SD DA ; STA ,B v` first, then the loop with `LDA ,B v` | XB06, XB17 |
| a 32-bit value worked out (`q4 + 1`) | `STD ,B p` (a pair), `COPY SD DA ; STA ,B v`, then the loop | XB21 |
| a value that is a 16-bit variable | `LDA I x` in the loop | XB16, XB20, XB22 |

Several stores of the same array each have their own word for the highest index (XB18). A BYTES parameter: the real
compiler says `ILLEGAL DATA TYPE "S"` (XB03); a BYTES declared in a routine is built with `COPY SB DA ; AAA 0 ; STA ,B
-172` in front (XB04) - ours refuses it by name (D13).

## 4. The words the front end makes behind a pair (D35)

A free pair in front of a single word does not change the rule "the first free single word, or a new one behind all":
`(a4 + b4) - c4 =: c4`, then a FOR whose limit is worked out, takes a new word behind the pair (XB30 to XB33). The pair
of XB21 (the 32-bit value stored into a whole BYTES) is the first free pair or a new one behind all.

## 5. What differs

Nothing among the probes named. On no list: `XB03` (the real compiler's message), `XB04` (refused: D13), `XW16` (refused by
the front end), `XF20` (refused by the front end).
