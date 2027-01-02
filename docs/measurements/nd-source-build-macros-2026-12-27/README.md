# Rebuilt L07 build-file macros

`L07-BUILD-MACROS.MAC` holds the macros ND's NPL units of SINTRAN III L07 call (`*LDASG FLAG`, `*NNC05, CNVBYADR`,
...) but whose build file is not in the sources. They are rebuilt from the words the carved L07 image holds at the
uses, and labelled as rebuilt. The words of every form are checked on the real MAC
(FMAC-1408D, ND-100 oracle lane) by `tests/mac/macro` (MANIFEST there) and against the L07 words by
`tools/npl/test_build_macros.py`. `IFILL-MACRO.MAC` (the other rebuilt macro) is in
`../nd-source-all-units-2026-12-26/`.

## LDXCM, ILDXC, ILDXS, STACM, STZCM

Every use of each has the same ARG, so the uses cannot show where ARG goes in the
word.

**Words read at every use.** The carved L07 image (065-S3SIPIT for U13, 016-S3SRPIT for U41, load address 032000)
was read at the address the unit's listing prints for each use. All 20 uses were read. U13's first STACM is at 041154
(IP-P2-SEGADM line 1602), and the image has the STACM words there.

| Macro | Uses | ARG (value) | Words at every use | Instruction |
|---|---|---|---|---|
| LDXCM | 7 (U13) | PAGLI (0) | 010005, literal cell 004322, 143301, 050002, 124002, 000000 | LDXTX 0 |
| ILDXC | 5 (U13) | PAGLI (0) | 140705 | LXCB 0 |
| ILDXS | 4 (U13) | BPAGL (7) | 140774 | LXSB 7 |
| STACM | 3 (U13, U41) | PROTE (2) | 010005, literal cell 004322, 143324, 050002, 124002, 000000 | STATX 2 |
| STZCM | 1 (U13) | PROTE (2) | 010005, literal cell 004322, 143325, 050002, 124002, 000000 | STZTX 2 |

**(a) A use with another ARG: none found.** Searched for the five names (as plain text, and with the parity bit set
on every character, or set as even and odd parity): the 45 units, all of NDInsight, the sintran.com mirror and the
ND software archive. The only hits are the same uses, and a write-up in NDInsight that quotes them. Also searched
for the word pattern itself in the carved K05, L07 and M06 images (`STT *+n`, `LDT I` of a cell, a TX instruction,
`LDT *+2`, `JMP *+2`, 0). The 6-word core-map form (cell 004322) occurs with LDATX displacements 0, 2 and 3 (that is
LDACM), but only with LDXTX 0, STATX 2 and STZTX 2: the displacements of these uses. LXCB and LXSB are one word each,
so a search for them cannot tell a macro use from any other use.

**(b) The family pattern.** In all 8 proved macros, ARG goes in bits 3-5 as ARG x 8. The uses prove it with more than
one ARG for LDASG (7 values), STASG (2), LDXSG (3), LDACM (3), ILDAC (3) and ILDAS (6). Bits 3-5 are the 3-bit
displacement field of the TX and SB instructions (manual ND-06.029.1 ND-110 Instruction Set: LDATX 1433A0,
STATX 1433A4, STZTX 1433A5, LASB 1407A0, LACB 1407A2, LXCB 1407A5; ND-06.026-1 ND-110 Functional Description: LXSB
1407A4, "A 3-bit displacement added to B included in the instruction opcode"). Each of the five has the same words
as a proved macro, with only the instruction changed:
- LDXCM, STACM and STZCM have LDACM's six words. Only the TX instruction differs (LDXTX, STATX, STZTX in place of
  LDATX).
- ILDXC and ILDXS are the one-word form of ILDAC and ILDAS (LXCB, LXSB in place of LACB, LASB).

With ARG x 8 in the displacement field, each use's ARG value gives exactly the word the image has. A macro with the
displacement written as a fixed number would give the same words. So **the place of ARG in these five rests on the
family pattern only**. The file says so in its header and above each of the five.

**On the real MAC** (2026-12-27, `ORACLE_MAC=2 tools/oracle/run-probes-npl.sh`, 0 diagnostics each): XM09 (the file
as it is now, every macro called with two ARG values) and XM18 (the file, then the five called with ND's ARG values).
XM18 gives 143301, 143324, 143325, 140705 and 140774, the L07 words.
