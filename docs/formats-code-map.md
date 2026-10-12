# Where the file formats are read and written

Written 2026-10-12. This is the map of every piece of code in this repository that reads or
writes a file format, and where each format is documented. It was made by a pure
documentation pass: names for bits and fields, and comments. No byte that a tool writes was
changed (proof: section 4).

Names of NDInsight documents are written `NDInsight/...` (a sibling repository, not a path
on disk). `LM nnnn` is a line of the ND Linker manual, ND-860289-2 EN; `RL nnnn` a line of
ND Relocating Loader, ND-60.066.04. The review that tells which NDInsight documents are
wrong, and where, is `docs/ndinsight-format-review.md`; the wrong places are marked in the
comments of the code with the words "doc bug" and the number of that review.

## 1. The code, one row per file

| File | Format | Reads or writes | What it does |
|---|---|---|---|
| `src/ndlink/nrf.h`, `src/ndlink/nrf.c` | NRF (ND relocatable format, ND-500 objects and libraries) | reads | Cuts one group out of the byte stream: control byte (5 bits control number, 3 bits NL), numeric field, symbolic field, LDN raw bytes. Names of control numbers, subcontrols, languages. |
| `src/ndlink/link.h`, `src/ndlink/link.c` | NRF orders (the loader); a.out objects (loading) | reads both, builds the program and data segments | Carries out the groups in the order the manual says: BEG (priority, language, address length), LIB, DEF, REF, LRF, ADI, ADA, FMO, REP, LDN, END (checksum) ... Builds the segments and the list of waiting references. Also loads an nd500-as object: relocations, symbols, the `planc_start` and `ndlib_` name rules, the order rules of `docs/ndlink/aout-object-order.md`. |
| `src/ndlink/aout.h`, `src/ndlink/aout.c` | a.out of nd500-as (magic 0411), pcc-nd500 tool chain | reads | Header (eight 32-bit numbers), text, data, relocations (8 bytes, bit-packed word), symbols (12 bytes), string table. |
| `src/ndlink/dom.h`, `src/ndlink/dom.c` | ND-500 domain file `:DOM`, header and area layout | writes | The 4096-byte header (file header, flags, trap block, language word, segment table with attribute bits), and the placing of the debug, link information, program and data areas in the file. |
| `src/ndlink/linkinfo.h`, `src/ndlink/linkinfo.c` | link information area of a `:DOM` (the symbol table of ND Linker B01, entry layout) | writes (and keeps the table in memory the way B01 keeps it) | One entry of 18 bytes plus the name: ELINK, SL, B5 (SAVE, OPER, NLE bits), IDENT, FLAGS (UDEF, DREF, DSYM, CLAB, DMPF), VAL, SIZ. The 128 chains, free lists, the 274-byte move, the end mark. |
| `src/ndlink/main.c` | command line of `ndlink` | reads NRF and a.out files, writes `:DOM` | Chooses the format of each input from its first four bytes; prints the load messages. |
| `src/brf/brf.h`, `src/brf/brf.c` | BRF (ND-100 relocatable format) | reads and writes | Group shapes, six-bit symbol code, checksum (two's complement), writer, reader, and the loader that turns one unit into an image with the kind of each word. |
| `src/brf/aout2brf.h`, `src/brf/aout2brf.c`, `src/brf/main_aout2brf.c` | a.out16 of nd100-as (magic 407B, 16-bit words, low byte first) to BRF | reads a.out16, writes BRF | Header (8 words), text, one relocation word per word, symbols (8 bytes), string table; stabs for MAIN and for a moved entry; turns each into BRF groups. |
| `src/brf/main_brfdump.c` | BRF | reads | Prints every group of a BRF file: place, load address, control number, name, words in octal, checksum ok or BAD. |
| `src/ndlink/tests/packed.h` | packed real domain (our own golden format, `NDDOMPK1`) | reads | Compares a whole `:DOM` file byte for byte with a real one kept as stretches that are not zero. Written by `tools/oracle/pack-domain.py`. |
| `src/ndlink/tests/covered.h`, `src/ndlink/tests/test_lists.c`, `src/ndlink/tests/test_oracle.c` | the `LIST` files of `tests/ndlink/order`, `tests/ndlink/whole`, `tests/ndlink/sintran` (one line per link) | reads | Reads the list lines and the folders of the golden domains; every golden file must be named by a live line. |
| `src/ndlink/tests/test_nrf.c`, `test_aout.c`, `test_dom.c`, `test_linkinfo.c`, `test_link.c` | NRF, a.out, `:DOM`, link information | build test input, read results | The expected values are literal real bytes, on purpose: a test that used the names of the code under test would test the code against itself. Each has a comment that names the field. |
| `src/ndlink/tests/e2e_nd500.c`, `e2e_chat.c` | `:DOM` (header and whole file), run under the emulator | reads | Compare our domains with the real ones. (`e2e_nd500.c` is edited by the ND-500 worker and was not touched here.) |
| `tests/bytes/bytes_nd500.c` | NRF objects of the real compiler against our a.out objects; the real compiler's `.LIST` (source line and NRF group lines) | reads | Compares what the loader makes of the two; reads the listing to name the source line of a place. |
| `tests/bytes/domains_nd500.c`, `tests/bytes/lengths_nd500.c` | `:DOM` whole file, link information entries, packed real domains; the lists `tests/bytes/DOMAINS`, `MATCH`, `OPEN` | reads | Compares our whole domain with the real one: header, link information entry by entry, places that follow from stated differences. |
| `src/brf/tests/test_brf.c` | BRF | reads, writes | Real bytes of PLANC-100 objects and of the library; names, shapes, checksum. |
| `src/be-nd100/tests/e2e_nd100.c` | `:PROG` of the ND-100 BRF-LINKER | reads | Compares the header (512 bytes) and the program words of two program files (`same_prog`). |
| `tools/oracle/pack-domain.py` | packed real domain | writes | Makes the golden `.packed` files. |
| `tools/oracle/check-code-lines.py`, `tools/oracle/gendoc100.py` | `NAME.CODE` (the LIST-BRF-CODE listing of a real BRF object: address, word, instruction) | reads | Check or copy listing lines into the documents. |
| `tools/oracle/planc100-oracle.sh`, `planc500-oracle.sh` | `.LIST`, `.BRF`, `.NRF`, `.CODE`, `.PROG`, `.DOM` as file names and file moves | moves files, no parsing | Run the real tools under the emulators and keep what they wrote. |
| `src/fe/support.c`, `src/fe/planc.h`, `src/lint/lint.h` | the name rule of a symbol file (`$INCLUDE`, default type `SYMB`, RM 10695) | name only | A `:SYMB` file is PLANC source text; there is no binary layout. |
| `src/be-nd500/emit.c` and `src/be-nd100` | assembly text for `nd500-as` and `nd100-as` | writes text | Not a file format with a byte layout here; edited by the other workers, not touched. |

Not in this map on purpose: `src/lsp/json.c` and `src/lsp/frame.c` (JSON and the LSP header
framing: a protocol, not a file format) and `external/` (a third-party library).

There is no code in this repository that reads or writes BPUN files or `:PROG` files except
`same_prog` above: the `:PROG` and BPUN writers are phase 3 and phase 9 todos of `PLAN.md`.
Nothing reads `.SYMB` as a structured file, and nothing reads a `.LIST` except
`tests/bytes/bytes_nd500.c`.

## 2. Where each format is documented

| Format | Documents in this repository | NDInsight document (a sibling repository) and what is wrong in it |
|---|---|---|
| NRF | `docs/ndlink-design.md`, `docs/ndlink/measurements.md` (4, 11), `docs/ndlink/aout-object-order.md` | `NDInsight/SINTRAN/File-Formats/NRF-FILE-FORMAT.md`. Doc bug 3: END checksum is the plain sum, not the two's complement. Doc bug 4: AJS has no symbolic field. Doc bug 5: LRF is carried out as REF by B01. |
| a.out of nd500-as | `docs/ndlink/measurements.md` (12), `docs/ndlink/aout-object-order.md` | None (`docs/ndinsight-format-review.md` section 1: no NDInsight document for a.out or a.out16). The source is `a.out.h` and `pass2.c` of the pcc-nd500 tool chain. |
| `:DOM` | `docs/ndlink/measurements.md` (3, 13), `docs/ndlink-design.md` | `NDInsight/SINTRAN/File-Formats/DOM-FILE-FORMAT.md`. No bug found; two things it does not say (VERSION and REVISION values, F0H or F8H in FLAGS) and one that is too loose (LINKLOCK, "random"). |
| Link information | `docs/ndlink/link-information-format.md`, `docs/ndlink/link-information-on-real-sintran.md` | `NDInsight/SINTRAN/File-Formats/LINK-FILE-FORMAT.md` (the old linker's `:LINK` is this entry in a 32-byte cell): no bug found. |
| BRF | `docs/be-nd100/brf-decoded.md`, `docs/be-nd100/design.md` | `NDInsight/SINTRAN/File-Formats/BRF-FILE-FORMAT.md` and `BRF-GHIDRA-LOADER-HANDOFF.md`. Doc bug 1: checksum is the two's complement, not the one's. Doc bug 2: a relative address counts the first word as 1. |
| a.out16 of nd100-as | `docs/be-nd100/design.md` section 3 | None. The source is `aout16.c`, `nd100-defs.h`, `ofile.c` of the nd100-as repository. |
| `:PROG` | `docs/be-nd100/design.md` section 6, `docs/be-nd100/byte-rules.md` section 4 | `NDInsight/SINTRAN/File-Formats/prog-fileformat.md` (layout) and `PROG-FILE-FORMAT.md` (older). Doc bug 6: header has eight words, the data-bank-copy last word is at byte 0EH. Doc bug 7: the bytes behind the data-bank copy are not zero padding. |
| BPUN | none in code | the BPUN section of `NDInsight/Installation/Communication/Ethernet/x/stripped/README.md`: right for 25 of 32 files tested, seven do not fit. |
| packed real domain | head of `tools/oracle/pack-domain.py` and of `src/ndlink/tests/packed.h` | our own format; no document elsewhere. |

## 3. What was done to each file in this pass

- Every bit-oriented field has an enum with one named constant per bit or per field, and the
  code uses the names: control byte of NRF (`enum nrf_control_byte`), the numeric bytes of
  BEG (`enum nrf_beg_numeric`), the language bit of the domain header
  (`NRF_LANGUAGE_MASK_BIT`, `enum dom_language_word`), the relocation info word of a.out
  (`enum aout_reloc_info`, `enum aout_reloc_length`), the a.out header and symbol offsets
  (`enum aout_header_offset`, `enum aout_symbol_offset`), the domain FLAGS byte
  (`enum dom_flag_bit`), the 32-bit segment attributes (`enum dom_att_bit`, all 22 bits),
  the trap numbers (`enum dom_trap`), the link information entry byte B5
  (`enum lit_b5_bit`) and flags byte (`enum lit_flag_bit`), the a.out16 header, symbol and
  relocation word (`enum aout16_header`, `enum aout16_symbol`, `AOUT16_REL_...`), the six-bit
  name code of BRF (`enum brf_name_code`), the `:PROG` header words (`enum prog_header_word`).
- Every format has, at its head, a table of the byte layout and the place where it is
  documented, and where the NDInsight document is wrong.
- The logic that has to give the real tool's bytes says which rule makes it so and where
  that was measured (for example `check_checksum` in `src/ndlink/link.c`, `brf_end_unit` in
  `src/brf/brf.c`, `dom_build_header` in `src/ndlink/dom.c`).

Known limits that stay as they were, and are written at the place: BEG with target machine
or operating system bytes is refused (`BUGS.md` N10); MIS arithmetic groups stop the link
(N1); common blocks are not made (N3); the debug area is empty (N9); no routine vectors
(linkinfo.c); segments other than the default one are not made.

## 4. Proof that no byte changed (2026-10-12)

- Nine gates, built with `-fsanitize=address,undefined`, stdin from `/dev/null`, all library
  variables set: `unit`, `ndlink_unit`, `brf_unit`, `tools_unit`, `ndlink_oracle`,
  `ndlink_chat`, `domains_nd500`, `e2e_nd500`, `bytes_nd500`. Before the change: 9 passed,
  0 failed, 0 skipped. After: 9 passed, 0 failed, 0 skipped.
- Files made before and after with the tools built before and after: 2241 output files
  (557 domains, 373 BRF objects from `aout2brf`, 381 `brfdump` listings, and the text
  every run printed). The md5 of all 2241 is the same.
- `e2e_nd100` (the `:PROG` comparison) compiles but was not run: it needs the ND-100
  emulator and the oracle image. Its change is names and comments only.

## 5. How the proof was made

1. Build a directory of its own with `-fsanitize=address,undefined`, and run the nine gates
   before and after.
2. Keep the three tools built before the change (`ndlink`, `aout2brf`, `brfdump`) and build
   them again after. Run both sets over the same inputs: every NRF object of
   `tests/bytes/golden` and of `tests/ndlink`, and every nd500-as object, each linked twice
   (default segment numbers, and `--table-segment 0 --file-segment 1`) with the real
   `PLANC-LIB.NRF`; every nd100-as object through `aout2brf`; every BRF file of `tests/brf`
   and `tests/nd100-golden` through `brfdump`. Compare the md5 of every output file and of
   the text printed. The inputs are copied once, so a change in the tree by someone else
   cannot move them.
