# ENABLE-TERMINATION-HANDLING: how L07 reads the terminal number (carve notes, MON lane high, 2026-12-28)

Why: the SIBAS E10 install on sintranx m36 stops on `ENABLE-TERMINATION-HANDLING BACKGROUND,36D,USER-BREAK`. Boot
627 (row MHR-RTWS0, terminal 1, SYSTEM) gave the own-terminal answers for 36D: `NO TERMINATION DEFINED!` with nothing
defined, `USER-BREAK TERMINATION ENABLED` with a termination defined. The older measurement (nd-lang round19, TSL3)
gave `NO BACKGROUND PROGRAM DEFINED!` for `BACKGROUND,9999`. Row MHR-ETHN (boot 690) asks 1D, 1, 36, 36D and 3777D.
These notes are what the carve shows so far, to check 690 against. Nothing here is built.

Source: NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/003-S3CP.dis` and `003-S3CP.ghidra-symbols.txt`
(hex addresses). No NPL source of ENTRM was found in NDInsight or ndmonlib.

## ENTRM (076450B) and DITRM (076452B)

- The command table (`command-processor/cmdtable-L07.generated.md` row 110) gives ENABLE-TERMINATION-HANDLING at
  ENTRM 076450B. ENTRM sets A := 1 and DITRM (076452B) A := 0; both go on at 076453B. The flag value is kept in
  B-171 (076455B).
- 076456B-076460B: A := 0, `JPL I` the word at 076611B (037045B, RBGUF), then `JMP I ,B -36` on its normal return.
- 076461B-076520B: the first parameter (RT or BACKGROUND). B-176 := A. A not 0 goes to 076521B (the background
  path, by the order of the code; NOT VALIDATED which value means which).
- 076521B-076522B: A := the word at 076623B (033336B, X130S: by its use, the text of the question `TERMINAL NUMBER:`,
  NOT VALIDATED), then `JPL I` the word at 076624B: 035705B, **AGPAR**. So the terminal number is read by AGPAR, the
  command processor's shared parameter reader.
- 076523B-076534B, after AGPAR:
  - A := B-147, stored in B-172; T := B-147; `SKP IF DA UEQ ST` with A and T loaded from the same word. Read as it
    stands, that test is always true. So either B-147 is changed between the two loads (it is not, in these
    instructions), or the compare is meant for another register. This is NOT understood yet.
  - Then A := B-141, T := 2, `SKP IF DA LST ST`: if B-141 is 2 or more, `JMP I` the word at 076612B (076776B, the error
    exit used elsewhere in ENTRM). What B-141 holds (the number of parameters? the kind?) was not read.
- 076535B-076540B: A := B-172, then `JPL I` the words at 076625B (010376B, no name in the symbol list) and 076626B
  (037572B, CHTER). By its name CHTER checks the terminal (GUESS, NOT VALIDATED). Its returns go to 076537B, 076540B
  (`JMP I` 076627B = 076762B) and 076541B.
- 076541B on: the number is kept in B-173 and looked up (`LDX ,B -173`, `JPL I` 076630B = 040117B, MBDYN). Its normal
  return sets B-200, steps B-170 and loads 25B into B-175 (a code); the skip return goes to 076553B.

## AGPAR (035705B)

- Three entries: 035705B (B-166 := 0, B-167 := 1), 035713B (B-166 := 2) and 035720B (B-166 := 0, B-167 := 0). Each
  saves L with `JPL I ,B -37`. Then B-142 := A (the question text), B-144 := 0, B-170 := 0, and `JPL I` 036000B and
  036001B (words not read).
- 035751B-035761B: if B-167 is not 0, it compares the character in A with 15B (CR) and 54B (comma).
- **The number reader itself (D suffix, octal by default) has not been found yet.** It is not in the part of AGPAR
  read here. The routines AGPAR calls through 036000B-036003B have to be read next.

## What 690 should be read against

- If 36D, 1D and 3777D all give the own-terminal texts while 9999 (no D) gave `NO BACKGROUND PROGRAM DEFINED!`, the
  D suffix matters to this reader, and the number with D is not taken as a terminal number in the way a plain
  number is. That reading is a GUESS until 690 and the number reader are both read.
- If 36 (octal) and 36D answer differently, the default base and the suffix are both in play.
