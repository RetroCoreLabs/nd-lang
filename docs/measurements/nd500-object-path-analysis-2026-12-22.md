# ND-500 object path: which tools write ND formats, what a.out cannot hold, and the options (2026-12-22)

Question (owner): "if you need to write ND format yourself, can we have reusable code from nd500-as and fix the
-as? I don't want to have many different tools doing somewhat the same. analyse!"

Read-only analysis. Every claim cites a file and line, or a measurement made for this page. Anything not proved
is marked GUESS. Repositories named here: nd-lang (this one), pcc-nd500 (RetroCoreLabs/pcc-nd500, the WSL clone
under `repos/ragge/pcc-nd500`, checked with `git remote -v`; head 40aba44), nd500x, nd100-tools, norsk_data
(the nd100-as source, remote RonnyA/norsk_data).

Side finding: the nd500-as installed on the WSL path (dated 2026-12-14) is NOT the binary in the pcc-nd500 clone
(dated 2026-12-10): their md5 sums differ (ce3dcd71... and a41229e7...). Which commit the installed one is built
from was not found out.

## 1. Every tool that reads or writes ND object formats or ND machine code

| Tool | Repository | Reads | Writes | Instruction encoder / decoder |
|---|---|---|---|---|
| nd500-as | pcc-nd500 `src/nd500-as` | ND-500 assembly text | a.out (magic 0411, pass2.c:314-320 `mk_header`, `hdr.a_magic = IMAGIC`) | its own tables: `instrtab.h` (2333 lines), `codetab.h` (1076), `oprndtab.h` (880), compiled by `tables.c` |
| nd500-ld | pcc-nd500 `src/nd500-ld` | a.out | a.out program | none (relocation only; cited in ndlink aout.h:9) |
| nd500-dis | pcc-nd500 `src/nd500-dis` (2658 lines) | a.out / bytes | text | decoder; its table `nd500_instructions.h` is GENERATED from nd500-as's tables by nd500-opcodes (nd500-opcodes README lines 1-7, 23) |
| nd500-opcodes | pcc-nd500 `src/nd500-opcodes` | nd500-as `tables.c` | tables in other forms | none of its own: links `tables.c` (README lines 3-9) |
| nd500x disassembler | nd500x `src/disasm/nd500_disasm.c` | memory | text | a decoder of its own; whether it uses the generated table: GUESS, NOT VALIDATED |
| PLANC ND-500 back end | nd-lang `src/planc/be-nd500` | IR | ND-500 assembly text for nd500-as | ALSO a partial encoder of its own: REAL8 instructions written as `.byte` (emit.c:392-410), far jumps as bytes (jumps.c:95, `raw_jump` jumps.c:1418-1445) |
| ndlink | nd-lang `src/ndtools/ndlink` | a.out (aout.c 149 lines, aout.h 254) AND NRF (nrf.c 152, nrf.h 252; usage: "an NRF file ... or an object from nd500-as") | NRF (`--emit-nrf`, emitnrf.c 899), :DOM (dom.c 399), dumps | none (relocation; a.out marks read by aorder.c 988) |
| nd100-as | norsk_data `nd100-as` (`aout16.c`, `ofile.c`, `nd100.c`) | ND-100 assembly text | 16-bit a.out, magic 407B (aout2brf.h:44-61) | its own (`nd100.c`, `instr.h`) |
| aout2brf | nd-lang `src/ndtools/brf/aout2brf.c` (603) | nd100-as a.out16 | BRF, through the brf.c writer (`brf_writer_init` used in aout2brf.c) | none |
| brf library / brfdump | nd-lang `src/ndtools/brf/brf.c` (773) | BRF (`brf_next`, brf.c:358) | BRF (`brf_writer_*`, `brf_group*`, brf.c:150-269) | none |
| MAC | nd-lang `src/mac` | MAC text | BRF with a writer of its OWN: `mac_brf.c` (292 lines, own `put`/`put_word` at lines 194-195, own BEG/END checksum at 260); it does not call `brf_writer_*` (grep: brf_writer_init only in src/ndtools/brf) | its own ND-100 encoder (mac_stmt.c and friends) |
| PLANC ND-100 back end | nd-lang `src/planc/be-nd100` | IR | ND-100 assembly text for nd100-as | none measured |
| nd100-dis | nd100-tools `nd100-dis` (1231 lines) | bytes | text | its own decoder |
| nrfdump.py, nrfcheck.py | nd500x `tools` | NRF | text | none |

## 2. What is done twice

| Job | Copies | Size measured |
|---|---|---|
| ND-500 instruction encoding | nd500-as tables (about 4300 lines of tables) and the back end's hand encodings (emit.c REAL8 table, emit.c:399-410; jumps.c raw jumps; 15 `.byte` writers: emit.c 7, jumps.c 7, regs.inc 1) | the back end's copy is small, but it is a second encoder, and it exists only because nd500-as cannot take an exact REAL8 constant or the jump forms |
| ND-500 decoding | nd500-dis (table generated from nd500-as, so one source) and nd500x's own disassembler (and RetroCore's C# CPU, not read here) | nd500x/nd500-dis sharing: GUESS, NOT VALIDATED |
| BRF writing | `src/ndtools/brf/brf.c` writer and `src/mac/src/mac_brf.c` writer | two writers of the same format in one repository |
| NRF reading | ndlink nrf.c and nd500x tools/nrfdump.py | the Python one is a dump tool only |
| NRF writing | ndlink emitnrf.c only | one copy - no duplicate today |
| a.out -> ND format conversion | ndlink emitnrf.c (ND-500, to NRF) and aout2brf.c (ND-100, to BRF) | same idea, two machines; not shared code |

## 3. What the a.out cannot hold that NRF needs - measured

Measured on the 1140 real PLANC-500 G objects in `tests/bytes/golden/*.NRF` (decoded with nd500x
`tools/nrfdump.py`, groups counted). Groups that occur: ADA 83038, LDI 82049, LDN 20415, DMO 11607, PMO 11045,
FMO 8367, ADI 8367, REP 5309, APA 4912, REF 4096, BEG 1153, END 1153, MSA 1132, DRF 1030, DDF 80, DEF 72. No LIB
group in the golden set (the LIB-mode probes are refused, BUGS.md B32). 15 objects hold 2 or 3 modules (more BEG
than files: 1153 against 1140).

The a.out holds: a header, text, data, text and data relocations, a symbol table and a string table (aout.h:15-22).

| NRF needs | a.out has a place for it? | How it is carried today |
|---|---|---|
| a symbol name with any characters: 211 distinct names in the golden objects, 24 of them not legal for nd500-as (23 start with `#`, e.g. `#UTI4` 1522 uses; 1 starts with a digit, `5STCO`); QK16's `+!`; B32's `MAIN@QG15` | YES. The string table is names ended by a zero byte (aout.h:21-22), so any byte but zero fits. The FORMAT is not the limit; the assembler's lexer is: `ID [_A-Za-z][_A-Za-z0-9]*` (pcc-nd500 lex.l:6) | renamed: `ndlib_X` = `#X`, `ndnum_X` = `X` (emit.c:1441-1454, turned back in aorder.c:44-63). `+!` and `@` names: refused |
| an exact ND REAL8 constant (55-bit fraction) | yes, they are just data bytes | the assembler converts decimal text through the host double (emit.c:392-397), so the back end writes the whole instruction as `.byte` |
| interleaving of program and data in one stream (PMO/DMO order) | NO: text and data are separate parts | marks `planc_syncN_t/_d` (aorder.h:36-40) |
| REP (declared storage) | no (`.space` is just zero bytes) | marks `planc_stoN_d`/`planc_enoN_d` (aorder.h:44-46) |
| late fields patched by ADI (frame sizes, forward jumps) | no | marks `planc_lateN_bB_t`, `planc_jmpN_t` (aorder.h:47-49) |
| ends of nested routines, routine data | no | marks `planc_rtN_t`, `planc_rdN_d` (aorder.h:50-53) |
| more than one module (BEG ... END twice) | no | marks `planc_modN_t/_d` (aorder.h:54-55); emit.c:3143 says `planc_modN_d` is no longer written |
| REF against DRF kind of a reference | no (an undefined symbol has no kind) | prefixes `ndref_` / `nddrf_` (aorder.h:34-35, emit.c:1503, 1601) |
| true odd length of text and data | no (nd500-as rounds to even, aout.h:149-150) | symbols `planc_text_end`, `planc_data_end` (aorder.h:31-33) |
| main start address(es) | no (`a_entry` is always 4, aout.h:157-158) | symbol `planc_start`, `planc_start_K` |
| LIB group (library mark per exported name) | no | nothing; refused (BUGS.md B32) |

So the a.out path already carries NRF through **eleven kinds of made-up symbol names** (the prefixes in
aorder.h:23-55), and ndlink turns them back. QK16 and B32 are not two odd cases; they are the same pattern meeting
its end. The QK16 and B32 entries in BUGS.md already say that a made-up name is wrong because "any other reader of
our object sees the made-up name". That holds for every row above, not just the two refused ones.

Correction to BUGS.md B32: "no record for a second module" is true of the format, but ndlink already loads
several modules from one a.out through the `planc_mod` marks (aorder.h:54-55, emitnrf.c `emit_module_break`).

## 4. The options

### a. nd500-as gets an NRF output (`-f nrf`) and ndlink reads NRF only

- What changes: pcc-nd500 nd500-as gains directives for what NRF needs (quoted names, `.module`, `.lib`, storage
  as REP, late fields) and a second writer next to pass2.c. ndlink already reads NRF (nrf.c), so it needs nothing
  new to read it.
- Removes: ndlib_/ndnum_ (quoted names), the REAL8 `.byte` (if a hex REAL8 operand is added too), all eleven mark
  kinds, aorder.c (988 lines) and the a.out half of emitnrf.c (899) - IF the owner decides the a.out route is
  retired. That is an architecture removal (global rule 0d): owner's decision, not part of this work.
- Risk: the NRF writer would then exist twice (pcc-nd500 and ndlink emitnrf.c) unless it is shared (option c).
  The byte equality with G (203 of 203 probes, emitnrf.c:5-7) was earned in emitnrf.c and would have to be earned
  again in the new writer.
- Other repositories: pcc-nd500 (the assembler). nd500x examples Makefile and the pcc C compiler keep a.out (the
  default stays a.out). sintranx: not a user of nd500-as by this search (grep of its build files found none).

### b. Extend a.out with what is missing

- Names: no format change needed (section 3, row 1) - only the lexer. Cheap and clean.
- Everything else (modules, LIB, REP, order, late fields): a.out has no record for them. Adding them means new
  sections or new symbol types that nd500-ld, nd500-dis and nd500-dump do not know. That is a private a.out
  dialect that only ndlink reads - an NRF in disguise. Not recommended beyond the names.

### c. One shared library: NRF writer (and later the encoder) used by nd500-as and nd-lang

- Move nrf.h + the group writer out of ndlink into a small library (call it libndobj; name not decided) in its own
  repository or in pcc-nd500, pinned as an external by both. nd500-as links it for `-f nrf`; ndlink links it for
  `--emit-nrf` and reading. One NRF writer, one reader.
- The encoder: nd500-as's tables are already the one source for nd500-dis (through nd500-opcodes). The back end's
  `.byte` encodings disappear once nd500-as takes an exact REAL8 operand and the raw jump forms; no second
  encoder library is needed for that. GUESS, NOT VALIDATED: whether the raw jump forms of jumps.c can all be written
  as assembler text after such a fix - each form in jumps_forms.inc must be checked.
- Cost: highest; touches pcc-nd500 build, nd-lang build, and adds an external to the chain.

### Which removes what

| | ndlib_/ndnum_ | QK16 `+!` | REAL8 `.byte` | LIB / B32 | the 11 mark kinds | one tool per job |
|---|---|---|---|---|---|---|
| b, names only (lexer) | yes | yes | no | no | no | yes |
| hex REAL8 operand in nd500-as | - | - | yes | - | - | yes (removes the back end's second encoder) |
| a, NRF output | yes | yes | with the REAL8 fix | yes | yes (if owner retires a.out route) | only with c, else two NRF writers |
| a + c | yes | yes | with the REAL8 fix | yes | yes | yes |

## 5. Recommendation, in order

1. nd500-as (pcc-nd500): accept a quoted symbol name (`"#UTI4"`, `"+!"`, `"MAIN@QG15"`) everywhere a name may
   stand, written to the a.out string table as it is. Then nd-lang drops ndlib_/ndnum_ (emit.c link_name,
   aorder.c aout_link_name) and QK16 compiles. Smallest change, no format change.
2. nd500-as: an exact REAL8 operand (hexadecimal 8 bytes), and check each raw jump form; then the back end's
   `.byte` encodings go and nd500-as is the only ND-500 encoder.
3. Move ndlink's NRF writer and reader (nrf.h, nrf.c, the group writer of emitnrf.c) into one shared library.
4. nd500-as `-f nrf`, using that library, with directives for modules, LIB, REP and late fields; a.out stays the
   default for the C tool chain and nd500x examples. That closes B32.
5. Only then, and only if the owner says so: switch PLANC to `-f nrf` and retire the mark symbols (aorder.c).
   Separately, and also the owner's call: MAC's own BRF writer (mac_brf.c) onto the shared brf.c writer.

## 6. Done 2026-12-23: the one NRF library, and what G writes for LIB and QK16

Owner decision 2026-12-23: the NRF writer becomes one shared plain-C library in nd-lang, `src/ndtools/nrf`
(CMake target `ndnrf`), with no PLANC or linker code in it, so another program (nd500-as, if the owner
decides so later) can link it.

- `nrf.h` / `nrf.c`: the format and the one reader (`nrf_read_group`), moved unchanged from ndlink.
- `nrfout.h` / `nrfout.c`: the one writer. `nrf_encode_group` (the one group encoder), `nrf_out_group`,
  `nrf_out_mode`, `nrf_out_load` (LDI / LDN), `nrf_out_storage` (REP), `nrf_out_beg`, `nrf_out_end`,
  `nrf_out_beg_library` (LIB groups). Tests: `ndnrf_unit`.
- Users: ndlink (`emitnrf.c` writes every group through it; `link.c`, `nrfdump.c`, `main.c` read with it),
  ndlink's unit tests (the hand writer `nw_group` of test_main.c goes through `nrf_encode_group`),
  `tests/bytes` (bytes_nd500, domains_nd500 through ndlinklib). The a.out side (aout.c, aorder.c, the a.out to
  NRF order in emitnrf.c) stays in ndlink: it reads PLANC's marks and is not part of the format.
- Byte proof: every probe of tests/bytes/MATCH (1148) compiled once, assembled, and written by the ndlink
  from before the move and the one after: 1148 of 1148 NRF files identical.
- Not changed, other copies found: `toolchain/nd500/pcc-nd500/src/lib/nrf` (a reader of pcc-nd500's own,
  used by nd500-dis and nd500-dump; another repository's code, not touched); the Python file makers
  `tools/oracle/docfacts/nrfmake.py` and `tests/ndlink/order/make-f-cases.py` (they write test files for the
  real linker, broken forms on purpose) and the Python readers nrfscan.py and nd500x's nrfdump.py.

Measured on the real PLANC-500 G, 2026-12-23 (tools/oracle/planc500-oracle.sh, NRF read group by group):

| Probe | What G wrote (LDI and LDN left out) |
|---|---|
| pre/CMD11 | BEG, DMO, LIB SHARED, DDF SHARED, END; then the main module. Bytes: `0a 00 02 70 20 06 SHARED 40 06 SHARED ...` |
| EXPORT xb, xr, xa under $LIBRARY-MODE ON (a probe written for this, not in tests/oracle) | BEG, DMO, LIB XB, LIB XR, LIB XA, DDF XA, DDF XB, PMO, DEF XR, ... END: the LIB groups follow the EXPORT list, before every definition; LIB has NL 0 |
| pre/QG15 ($MODULE-LIBRARY-MODE) | BEG, DMO, DDF STACK@QG15, REP, END; BEG, DMO, LIB MAIN, PMO, DEF MAIN@QG15, MSA, DRF STACK@QG15, ... END |
| exp/QK16 | one module; DEF '+!', DEF '*!', REF '+!', REF '*!' under these very names |

Built in the library from this: `nrf_out_beg_library` (BEG, DMO, one LIB per name in the order given), test
seen failing first. A name of any bytes (`+!`) was already written by the group writer (test `symbols`).

What is still open, and why: the PLANC objects reach the writer only as nd500-as a.out files, and the a.out
has no record for a LIB group or a second module, and nd500-as takes no name like `+!` (sections 3 and 5).
The library can now write both; what carries them from the compiler to the writer is the open owner question
(section 4, options a and c; B32, QK16). ndlink's loader also stops at a LIB group (B32).
