# Where ND's NPL source units go out of step with L07 (2026-12-26)

Follows `../nd-source-all-units-2026-12-26.md` (39,149 of 56,231 words equal, 508 npl errors). Question: in the units
with the most different words that are not after an error of our npl and not in a known option block, where do the
words first go out of step, and why?

Run: a fresh Release build of the working tree in a new WSL build folder; `all_units.py` on all 45 units gives the
same totals as the measurement above (39,149/56,231, every unit's equal/compared and error count unchanged).
Compiler: `src/npl` and `src/mac` of the working tree at commit 57138b8f3.

## Answer

The "2-word shift before NEWOP" in U12 is not one cause but the sum of three, each read in both our words and the image:

| Where (U12, NPL line) | Ours | Image (065-S3SIPIT) | Words of shift | Cause |
|---|---|---|---|---|
| 154 `X.MEMAD=:9XMA` | `LDA 13,X`, no store (our npl: `ILL. OPERATION -9XMA-`) | `LDD 13,X`, `STD 9XMA` | ours 1 shorter | MEMAD is declared `DISP 15; INTEGER`, the image uses it as a DOUBLE (also at line 370: `LDD/STD 13,X`) |
| 223 `X:=PUNDF(A)` | `LDX ,X I (PUNDF` + a pool cell holding 42 | `LDX 34,B,X` (056442), no cell | ours 1 longer | PUNDF is declared `INTEGER ARRAY` (global), the image has a B-relative array at displacement 42 = its list value |
| 305 `)FILL` after 3 x `CALL CHSEN` | 1 cell for CHSEN | 3 cells holding CHSEN (066602) | ours 2 shorter | **our mac differs from the real MAC**: see below |

Net: ours 2 words shorter before TER42, so with TER42's distance the start of the unit is 2 words off. U12's other
different words are the moved addresses after these (pool cells of RETOP, NEWOP, RETRY 2 off), and SUSI3 (`SAT 26`
where the image has `LDT 26,B`, lines 368 and 380).

### A MAC difference (real FMAC-1408D, measured)

Probes `probes/SH05.mac`, `SH06.mac` (MAC text, `ORACLE_MAC=2 tools/oracle/npl-oracle.sh --batch`, `000000 DIAGNOSTICS`
on both), BRF groups decoded with `brfgroups.py`:

- A literal `(NAME` whose NAME is **not yet defined at the use and is defined before the `)FILL`** gets **one cell per
  use** in the real MAC: SH06, 3 x `JPL I (QX` and 2 x `JMP I (QY`, both defined before the `)FILL`: 5 cells
  (`LR 7`/`AFR 13 1`, `LR 11`/`AFR 14 2`, `LR 7`/`AFR 15 3`, `LR 11`/`AFR 16 4`, `LR 7`/`AFR 17 5`).
- When the name is **still undefined at the `)FILL`**, the uses **share one cell**: SH05, `QY` defined after the
  `)FILL`: one `LR 0` with `AFR 12 2` and `AFR 12 4`.
- Our mac shares the cell in both cases (`literal_intern`, `src/mac/src/mac_expr.c`): SH05 3 cells real / 2 ours,
  SH06 5 real / 2 ours. Not equal BRF bytes.

That is exactly U12: CHSEN (label at line 298, before the `)FILL` at 305) has 3 cells in the image, ERRET (label at
line 307, after it) has 1. The real NPL-1896D writes the same MAC text as ours for these forms (`probes/SH01`, `SH02`:
`JPL I (QX` for CALL and `JMP I (QY` for GO FAR; our npl's text equal byte for byte), so the difference is in mac,
not npl. Not fixed here (measure only); it is not in `docs/BUGS.md` yet.

### DISP names and far GO (real NPL-1896D, measured)

- `probes/SH07.npl` (`DISP 3; INTEGER QQ; PSID`, `A:=X+"QQ"`): `ADD (QQ`; `SH08` (`SYMBOL QQ=3`): `AAA 3`. Both 0 errors.
- `probes/SH09.npl` (`GO QX`, 200 words, then `SUBR QX`): `JMP QX`, 0 errors. What the real MAC does with that
  displacement was not run.
- Our npl's MAC text equals the real one for SH07, SH08, SH09 (`cmp`).

### DISP arrays (real NPL-1896D, measured)

`probes/SH03.npl`: `DISP 42`, `INTEGER ARRAY PUNDF`, `PSID`, then `X:=PUNDF(A)` gives `PUNDF=42` and `LDX ,X ,B PUNDF`
(the image word 056442); `0 ERRORS DETECTED`. With bounds, `INTEGER ARRAY PUNDF(0:7)` in a DISP is refused
(`SH04`: `ILL. ELEM -PUNDF-`). Our npl writes the same MAC text for SH01..SH04 (`cmp`).

## Per unit: the first places out of step

Read with `shifts.py` (our word and the image word side by side, both decoded, our MAC line and the NPL line; `--scan`
gives the runs of the shift that makes the words equal; `--groups` the label groups `all_units.py` placed).

| Unit | Different words | First places out of step (read) | Cause |
|---|---|---|---|
| U12 IP-P2-SCSI-OPDI | 297 | above | MEMAD DOUBLE, PUNDF DISP array, mac literal cells; SUSI3 DISP |
| U11 IP-P2-SCSI-MAGTP | 616 | (1) the second group (407 words, ours 001000-001627) is placed at **U12's CHSEN** (066602): U11 has a local label CHSEN too; at its own distance 064144 those words are in step (scan); (2) line 258/262 `X.ABAD3` `LDA 19,X` vs `LDD 19,X`; (3) lines 264-268 `RERRCOUNT(0)`, `RHSTAT(X)`, `WERRCOUNT`, `WHSTAT`: ours `,X I (NAME`, image `29,B,X` `25,B,X` `37,B,X` `33,B,X` = the list values 35, 31, 45, 41: 4 pool cells, shift 4 | placement by a label name used in two units; ABAD3 DOUBLE; 4 DISP arrays |
| U39 RP-P2-N500 | 809 | the image grows 36 words over the unit. Each of the 12 `*CNVBYADR`/`*CNVWADR` lines is 1 word in ours (`000000`, the name is not defined by our build) and 3 code words in the image (first one read, line 289: `154605 061045 156772`); the shift steps by 2 at each of the 12 lines' addresses (000106, 000566, 001246, 001311, 001771, 002246, 002325, 002465, 003034, 003065, 003111, 003126). The other 12 are pool cells; read: line 266 `A:=SWMSG+"SWPINFO"`, ours `AAA 105` (SWPIN a SYMBOL), image `ADD` through a cell holding 105 | the CNV forms (no build file we have defines them; known class); a SYMBOL the image adds through a literal cell |
| U21 MP-P2-PERF-CODE | 903 | line 925 `MPRFUNCTION=0`: ours `SAA 20`, image `LDA 16,B`; line 1078 `+"FOPTDESCR"`: ours `AAA 3`, image `ADD` through a cell holding 3 (1 word); line 946-959: the pool one word nearer in the image (not read why) | SYMBOL that the image uses as a DISP; SYMBOL added through a cell; one unknown |
| U16 MP-P2-DIMIR | 261 | line 345 `GO DMTWQ` (DMTWQ a SUBR 639 lines later, L07 152234): ours `JMP DMTWQ` (1 word), image `JMP I` through a pool cell; the distance grows 1 word per label group (150010, 011, 012, 011, 012, 013, 014) | not npl: the real NPL-1896D writes `JMP QX` for a GO to a SUBR 200 words later (SH09). That L07 was built from `GO FAR DMTWQ` is GUESS, NOT VALIDATED |
| U42 RP-P2-TAD | 299 | line 282 `T:=TDTAFI; X:=TDTALA`: ours `SAT 15`/`SAX 16` (SYMBOL), image `LDT 13,B`/`LDX 14,B`; same at 288, 340; groups step 115717, 720, 721 | SYMBOL that the image uses as a DISP (no length change); the +1 steps not read |
| U03 CC-P2-COMMON | 336 | not placed: 26 of 7,903 words compared; the labels give distances 0, 4, 42, 104, 127, 203, 231, 225 ... (no two groups alike) | unknown: GUESS, NOT VALIDATED that the unit is not one piece in the resident image |

## Causes, grouped

Instances read in the units above. The words each one costs are the shift it makes times the words up to the next
label group; that is not counted apart (the `moved` class of `classify.py` holds them together).

| Cause | Kind | Instances read | Rule that would decide it from the image |
|---|---|---|---|
| X-relative operand of the wrong width (MEMAD, ABAD3 INTEGER, image `LDD/STD d,X`) | declaration | 2 names (U12, U11), 5 words | our MAC `LDA/STA ,X NAME` against the image's `LDD/STD` (or `LDF/STF`) with the same displacement and mode -> `DISP v; DOUBLE NAME; PSID` (REAL for LDF/STF). `image_kind` gives nothing for X-relative today |
| global `INTEGER ARRAY` that is a B-relative array (PUNDF, RERRC, RHSTA, WERRC, WHSTA) | declaration | 5 names, 1 pool cell each | our `,X I (NAME` against the image's `,B ,X` with displacement = the value -> `DISP v; INTEGER ARRAY NAME; PSID` (form measured, SH03) |
| SYMBOL used as a B-relative field (SUSI3, MPRFU, TDTAF, TDTAL) | declaration | 4 names | the earlier "198 words" class: our `SAA/SAT/SAX v` against `LDA/LDT/LDX v,B` |
| SYMBOL that the image adds through a literal cell (SWPIN 105, FOPTD 3) | declaration | 2 names, 1 pool cell each | our `AAA v` against the image's `ADD` through a cell holding v -> `DISP v; INTEGER NAME; PSID`: the real NPL writes `A:=X+"QQ"` as `ADD (QQ` for a DISP name and `AAA 3` for a SYMBOL (SH07, SH08) |
| a forward literal defined before its `)FILL` shares one cell in our mac, one cell per use in the real MAC | **mac difference** | U12 CHSEN (2 cells) | none needed: mac must copy the real MAC (SH05, SH06) |
| `*CNVBYADR`, `*CNVWADR`: 1 word in ours, 3 in the image | build file not found | U39 12, U04 4, U44 1 uses | none: the definition is missing |
| a local label with the same name as an L07 symbol of another unit (CHSEN in U11; ERR in U21, U42) | placement in `all_units.py` | U11: 407 words compared in the wrong place | the label groups take any L07 value of the label's name; a group far from its neighbours is not checked |
| GO to a far SUBR: `JMP NAME` in ours, `JMP I (NAME` in the image (U16 DMTWQ) | not npl (SH09); version difference GUESS, NOT VALIDATED | 3 uses in U16 (lines 345, 706, 755), only 345 read | none found |
| U03 not placed | unknown | | |

Version difference: none shown. Compiler (npl) difference: none found; the probes give the real NPL-1896D's MAC text.

## Files

- `shifts.py` - the side-by-side reader, scan and group list (reuses `../nd-source-pilot2-2026-12-26/place.py`,
  kernel-match and `../nd-source-all-units-2026-12-26/all_units.py`, and NDInsight's `nd100_disasm.py`).
- `brfgroups.py` - the groups of a BRF file the real MAC wrote (it has no END group, so `brfdump` prints none).
- `probes/` - SH01..SH09 sources; the real compiler's and MAC's outputs are in the README text above.
