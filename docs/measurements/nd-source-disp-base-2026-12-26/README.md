# Outside names whose list value is no DISP value: which base register the L07 image uses (2026-12-26)

Question: the names U30 addresses `,B` have L07 values 170200..170564, outside -128..127. Is each such group a record
whose base register holds one fixed address, and can that address be found from the image alone?

Answer, measured: **yes.** These names are not DISP fields. They are BASE variables, or fields off a base-field
address loaded into X. The image displacement is `value - base`. The base is the same for every name of one block. It
is visible in the image (value minus displacement) and in the L07 lists as a symbol of its own.

## How it was measured

`disp_base.py` (this folder) runs `../nd-source-all-units-2026-12-26/all_units.py` `run_unit` on all 45 units, with
nothing copied from it. Two kernel-match functions are wrapped, in this process only:

- `image_decl`: a DISP that does not fit becomes `DISP` of its value's low 8 bits, so the statement keeps its single
  word and the code behind it stays in place. Prelude DISP lines that do not fit are changed the same way.
- `image_kind`: every call is recorded.

A use is one listing row whose MAC operand names exactly one outside name (kernel-match `image_kinds`). For every
outside name whose L07 value does not fit (`disp_fits`), the image word at each use was decoded (`_mri`). A `,B` or
`,X` word gives `base = value - signed displacement`.

The source block of a name is the BASE or DISP statement open at its declaration in `s3vs-4.symb` (found by address
column and `canon5`). The compiler is ours, Debug build of the working tree. `result.json` holds every use word by
word. `summary.txt` (made by `summarize.py`) holds the per-unit tables and every disagreeing use.

## Result per unit

`,B` uses (direct or I) of names with an out-of-range value:

| Unit | Source block | Names with `,B` uses | On the most common base | Other bases |
|---|---|---|---|---|
| U30 PH-P2-OPPSTART | `BASE SBFIELD` (s3vs-4.symb line 16995, ESAB line 17203, addresses 170200..170564) | 139 | **170400**: 645 uses, 132 names | 43 uses spread over 22 different bases (largest 170401 with 7 uses, 170377 with 5), listed word by word in `summary.txt` |
| U30 | names my block lookup did not place (a few, like 1CLTIMER and CINDADDR, are in SBFIELD by their symb line, so this is a defect of the lookup) | 29 | 170400: 49 uses, 12 names | 1 use each, 21 bases |
| U31 PH-P2-RESTART | BASE SBFIELD | 1 | 170400: 1 use | - |
| all other units | - | 1 to 13 | no base repeats: every base has 1 use (2 at most) | GUESS, NOT VALIDATED: these are code-shift words, not a base |

The out-of-range DISP lines of the generated prelude (U14, U21, U33, U35, U36, U38, U41, U44) **have no `,B` use at
all**. Their uses are `,X`:

| Unit | Names (L07 value) | Image word mode | value - displacement |
|---|---|---|---|
| U14 MP-P2-1 | PERR 4655, ACTLV 4656, IBITN 4657 (2 uses), PESER 4660, PEAER 4661 | `,X` | **005055** at all 6 uses |
| U21, U36, U38, U41 | TTIFI 144032, PASST 144037, BPIUS 144157 | `,X` | **144200** at all 5 uses |
| U33, U35, U36, U44 | 9CLO0 4127, 9CLO1 4130, PASST, BPIUS, BC1SE | - | no use recorded |

The 43 U30 uses that are not on 170400 were not looked at one by one. In most of them our operation differs from the
image's in the listing, for example ours 044400 against the image's 060722. GUESS, NOT VALIDATED: the code is shifted
there. No name has every one of its uses off 170400 except the 7 names whose only uses are among those 43.

## How ND wrote them (quotes from NDInsight SINTRAN/NPL-SOURCE)

The SBFIELD block, `s3vs-4.symb` lines 16995-17203 (PH-P2-START-BASE.NPL line 20):

    170200   BASE SBFIELD
    170200   INTEGER XIOBUTAB:=IOBUTAB    % ADDRESS OF IOBUTAB
    170343   INTEGER POINTER ICINDADDR
    170344   DOUBLE POINTER CINDADDR=ICINDADDR
    170564   INTEGER XXSWTYPE             % FLAG FOR FIXED 30/60/90 MB DISC (PHOENIX)
    170565   ESAB

Its users load B from the base name, for example `s3vs-4.symb` line 20304, `044415   "SBFIELD"=:B`. The name is in
the L07 list: `SYMBOL-2-LIST`: `SBFIE=170400` (and `XSBFI=170400`).

The U14 names (`s3vs-4.symb` 48320-48323, MP-P2-1): a DISP block that ND put out of use, with the reason:

    071455   %DISP -200       % USING GLOBAL BASE INSTEAD.
    071455   %       INTEGER PERR,ACTLV,IBITNO,PESERR,PEAERR,SADINSTR

and the use (MP-P2-1.NPL lines 1109-1111):

    054351          X := "B14"                      % X POINTS TO BASE-FIELD FOR ENT14
    054355          A =: X.PERR                     % TO E14.PERR

The L07 list has `B14=005055`. The 144xxx names: the L07 list has `BFIEL=144200` (SYMBOL-1-LIST). Their declarations
are not in s3vs-4.symb (not found there). Where BFIELD is declared: not found.

The manual: ND-60.047.03 section 3.1.2.1, "BASE BA" in MAC is `BA=*+200`, and a base variable is addressed as
`LDA BVAR1-BA,B`. 170200 + 200 = 170400 = SBFIE.

## The general rule that follows

An outside name whose value does not fit a DISP, and whose image uses are `,B` or `,X`, is a variable of a base field.
Its displacement is `value - base`. The base comes from two places:

1. **from the image**: `value - signed displacement` is the same at the uses of all the names of one block. U30: 645
   uses of 132 names give 170400. U14: 6 of 6 give 005055. The 144xxx names: 5 of 5 give 144200.
2. **from the lists**: the base field's own symbol has exactly that value (SBFIE 170400, B14 005055, BFIEL 144200),
   which also equals "BASE address + 200" (manual 3.1.2.1).

The prelude form the image needs: `DISP d; <type> NAME; PSID` with `d = value - base`, which fits -128..127 for every
name of a 256-word block. This is the same as U30's 170343 as `DISP 177743`.

The rule must take the base from a cluster of names that agree, never from one use. Single uses scatter (see the "all
other units" row), so a base given by only one name is not evidence. The rule is not in kernel-match yet: measured
only, nothing coded.

Not checked: the image words that load B or X with the base (for example the word at 044415 for `"SBFIELD"=:B`).
