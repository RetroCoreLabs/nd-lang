# TODO

Open work. Every item was checked on 29-SEP-2026 against the source and, where marked
"(run)", reproduced with the tools in `bin/`. Each item also says whether fixing it would
change anything NDIX or nd500x depends on:

- **Safe** - nothing in the NDIX build, the NDIX runtime or nd500x reads what the fix changes.
- **Coordinate** - something outside this repository depends on the current behaviour; the
  note says what has to change with it.

How NDIX uses this toolchain (so the notes below can be checked):

- NDIX kernel (its `GENERIC/Makefile`): `nd500-cc -c -O` and `nd500-cc -E` found through
  PATH, `nd500-as` and `nd500-ld` from this repository's `bin/`, link
  `nd500-ld -i -m -o vmunix -e start`, then `nd500-symorder` (a 56-line list) and
  `nd500-splitseg`. No `-g`, no `-am`, no `-l`, no `-r`, no hand-written stabs.
- NDIX userland (nd500x `tools/ndix/*.sh`): runs `nd500-cpp`, `nd500-cc1`, `nd500-cc2`,
  `nd500-as` one by one (never `nd500-cc`), links with `nd500-ld -e start -x -d`, reads
  `nd500-dump -u/-s/-a` output, builds the disk image with `nd500-mkfs` and `nd500-mkproto`.
- nd500x reads a.out files and `.map` files (`src/ndlib/ndlib_symbols.c`, `ndlib_aout.c`),
  all metadata as big-endian, map lines in the current `file:line (T) -> 000000  # TEXT`
  format. It has its own instruction table; it does not use `nd500_instructions.h`.

When an item is done, delete it and put any lasting finding in the code comment or
document it belongs to.

## Assembler

- [ ] **Debug builds cannot be linked (run).** Stab entries are written with a raw
      `fwrite()` (`src/nd500-as/stab.c:286-297`), so their fields come out in mixed byte
      order: `n_strx` and the `.stabd` `n_value` little-endian, `n_desc` and the `.stabs`
      `n_value` big-endian. `nd500-ld` rejects every object compiled with `-g`
      ("bad string table index (pass 1)", `ld.c:1087`) and `nd500-dump -s` crashes on it
      (segmentation fault). Writing the entry with `aout_pack_nlist()` alone is not enough:
      `i_get()` hands back big-endian bytes for some fields and host values for others, so
      the values must be made consistent first (this is the same cause as the next item).
      *Coordinate:* NDIX has no stabs (not affected). nd500x loads every symbol-table name
      (`ndlib_symbols.c:250-261`) without skipping stab entries (`n_type & 0xE0`); once
      `-g` programs link, stab names such as `add:F1` would appear as symbols. Add that
      filter to nd500x in the same change.
- [ ] **C line numbers in `.map` files are byte-swapped (run).** C line 5 appears as
      `t.c:1280` (0x0500). `v_str_cvt(T_S_INT)` returns big-endian bytes
      (`arithmetic.c:592-605`), `i_get()` copies them into a host `unsigned short`
      (`stab.c:206-208`) and `scan_stabs_for_c_lines()` reads that as the number
      (`pass2.c:78`, `:106`). Addresses are correct. *Safe:* only `-am` output changes;
      nd500x's C-level stepping and breakpoints start working. Do it together with the
      next item.
- [ ] **Assembly lines in `.map` files are named after the C file (run).** With a `.file`
      directive (the compiler always emits one), every assembly-line entry carries the C
      file name with the `.s` line number, e.g. `t.c:24` for `t.s` line 24
      (`pass2.c:545`). nd500x tells C and assembly entries apart by the extension
      (`ndlib_symbols_get_c_mapping()` / `get_s_mapping()`), so today assembly lines show
      as C lines and no `.s` mapping is found. The fix must keep the real `.s` name in its
      own variable: `file()` overwrites `infilename` too (`interface.c:50`). *Safe:* only
      `-am` output changes; NDIX builds no maps.
- [ ] **`[MAP-DEBUG]` lines on stderr (run).** `pass2.c:549` and `:558` print one line per
      map entry whenever a map is written (inside `if (mapflag && mapfd)`, `:475`). Remove
      them or put them under `#ifdef DEBUG`, and drop the mention in
      `src/nd500-as/README_MAP_FILES.md` and `docs/toolchain/tools/ND500-AS.md`. *Safe:*
      nothing reads them.
- [ ] **`v_str_cvt()` case `T_S_INT` assumes a little-endian host**
      (`arithmetic.c:592-605`). Only matters on a big-endian build host; the hosts in use
      (x86-64, ARM64) are little-endian. A rewrite with shifts must give identical bytes
      there, including the zero high word that `.quad <expr>` gets today. *Safe*, low
      priority.

## Linker and tools

- [ ] **`nd500-ld -l<name>` crashes (run).** Segmentation fault at `ld.c:2328`: `getfile()`
      writes into the string literals `"/usr/lib/libxxx..."` / `"/usr/local/lib/libxxx..."`.
      Copy them into char arrays. *Safe:* nothing in the NDIX build passes `-l`.
- [ ] **`nd500-ld` prints `[DEBUG] load2td:` lines on every link (run).** Six lines,
      `ld.c:1740`, `:1745`, `:1759`, no debug guard. *Safe:* nothing parses ld's stderr.
- [ ] **`nd500-dis` decodes `entfn` wrongly (run).** `entfn 0x12345678, r4`
      (`de 12 34 56 78 d3`) is shown as `entfn $0x12,$0x34` and every instruction after it
      is decoded out of step. `entfn` is missing from the fixed 4-byte first-operand list
      (`src/nd500-dis/nd500-dis.c:1334-1338`); its template is `O_DIR + O_WS` like `entf`
      (`src/nd500-as/oprndtab.h:348-353`). *Safe:* nd500-dis text output only.
- [ ] **`nd500-opcodes -f c` writes an invalid array (run).** It declares
      `nd500_instructions[538]` (`count_instructions()`, `nd500-opcodes.c:1723`) and writes
      1078 entries; `gcc` warns "excess elements in array initializer". The generated
      `nd500_instructions.h` also says "538 total variants" over 1078 rows (`:1743`); use
      `count_instructions_expanded()` (`:1200`) for both. *Safe:* nothing uses `-f c`;
      the `-f disasm` change is a comment only.
- [ ] **`nd500-symorder` overflows its order list past 100 lines.** `order[SPACE]`,
      `SPACE` 100 (`nd500-symorder.c:44`, `:51`), no bound check in the read loop (`:89`).
      *Safe:* the NDIX kernel list has 56 lines.
- [ ] **`nd500-symorder` does not renumber relocations.** It only reorders the symbol
      table (`:199-230`); relocation records refer to symbols by index. No harm today:
      `nd500-ld` writes no relocations unless `-r` is given (`ld.c:1390-1391`) and the
      NDIX `vmunix` has 0 relocation bytes. Make it refuse input that has relocations.
      *Safe:* `vmunix` output does not change.
- [ ] **`nd500-splitseg` usage text says OMAGIC only**
      (`src/nd500-splitseg/nd500-splitseg.c:320`); it accepts OMAGIC and IMAGIC (`:47`),
      and `nd500-ld -i` writes IMAGIC. *Safe:* text only.
- [ ] **`aout_has_undefined_externals()` comments are wrong.** `src/include/aout_utils.h:56`,
      `:67-70` and `src/lib/aout/aout_utils.c:25` say common symbols are excluded; the code
      counts every `N_UNDF|N_EXT` symbol (`aout_utils.c:88-101`), which is the right
      behaviour (a file that still has commons is not fully linked). Fix the comments only.
      *Safe.*
- [ ] **`nd500-gentest` generates only the `w` data type and register 1.**
      `get_prefix()` and `get_register_suffix()` always return `w` and `1`, and the
      test blocks hard-code `w`; the JSON rows for BI/BY/H/F/D and registers 2-4
      (which differ only in `opcode` and `variantNumber`) give identical lines.
      Generating them needs expected values per size (BY/H wrap, BI is 0/1, F/D
      need exactly representable values). The unused `process_json()` can go.
      *Safe:* nothing uses gentest output.
- [ ] **RDUS and TSET accept register operands.** RDUS has template `O_GEN`
      (`src/nd500-as/oprndtab.h:725`), which includes `O_REG` and `O_CON`; TSET
      (`:551`) includes `O_REG`. The manual (ND-05.009.4 section 16.25, 8.13) says
      register and constant operands to RDUS/TSET cause an illegal operand
      specifier trap, and nd500x traps (`src/cpu/instructions/SYSTEM/Rdus.c:73-80`).
      The table is identical to the 1988 NDIX assembler. Which of ALT/DESC are legal
      is not stated in the manual. *Safe:* the compiler and NDIX never use rdus.
- [ ] **`nd500-dis` decodes `loop`, `loopi` and `loopd` with the wrong
      displacement size (run).** The assembler emits `E1 41 D1 00 05` for
      `w loopi`; the manual lists 0E1H as W LOOPI:H (halfword displacement);
      nd500-dis reads a byte displacement and loses step for the rest of the file.
      *Safe:* nd500-dis text output only.

## Disk image tools

All four were reproduced on small scratch images; the NDIX image build (nd500x
`tools/ndix/mkimage.sh` and `tools/ndix/userland/rebuild.sh`: one `nd500-mkproto` run on a
fresh `nd500-mkfs` image, no comments in the proto files, largest file 497,551 bytes)
hits none of them. All four come from the 1987 NDIX `mkproto.c` and were kept by the port.
`nd500-mkproto` stamps the current time into every inode, so two runs never give
identical images; compare with a fixed clock or ignore the time fields.

- [ ] **Full disk writes over block 0 (run).** `alloc()` returns block 0 without counting
      an error (`src/nd500-mkproto/nd500-mkproto.c:336-344`) and `newblk()` writes there
      (`:390-391`). Reproduced: a directory whose block could not be allocated had its
      entries written over the boot-block area, exit status 0. `rebuild.sh` ignores the
      exit status. Exit non-zero instead. *Safe:* no change when there is enough space.
- [ ] **A `:` comment on the last line with no newline hangs (run).** The loop at `:285`
      has no end-of-file check (exit 124 under `timeout 10`). *Safe:* the NDIX proto files
      have no comments.
- [ ] **A second run on the same image reuses inodes (run).** The counter always starts at
      10 (`:119`, `:370`) without checking `cg_iused`; two runs made two names share
      inode 11. Keep starting at 11 and only skip inodes already marked used - starting
      at the first free inode would renumber every file and change every NDIX image.
      *Safe* in that form: a fresh image has inodes 11 and up free.
- [ ] **Files of 2048 or more blocks corrupt their block list.** After
      "indirect block full" the block list starts again at slot 0 (`:393-398`); with an
      8192-byte block the limit is 16,769,024 bytes. Stop with an error, or add double
      indirect blocks (nd500x's image reader already handles them). *Safe:* the largest
      NDIX file is 497,551 bytes.

## Build, install and compiler driver

- [ ] **Installed `nd500-cc` runs its passes from the repository `bin/`.**
      `src/compiler/driver/Makefile:9-16` compiles the repository `bin/` paths into the
      driver and `make install` does not rebuild it. The `-B<prefix>` work-around does not
      work with installed names: `-B` appends `cpp`, `cc1`, `cc2`, `as`, `ld`
      (`cc.c:557-583`) and the installed files are called `nd500-*`.
      *Coordinate:* the NDIX kernel Makefile finds `nd500-cc`, `nd500-symorder` and
      `nd500-splitseg` through PATH. On the build machine `/usr/local/bin` holds copies
      from November 2025 that differ from `bin/`; the installed `nd500-cc` still runs the
      current passes only because of this behaviour. Before changing it, reinstall
      `/usr/local/bin` or always build NDIX with this repository's `bin/` first in PATH
      (as the NDIX `BUILD_GUIDE.md` says).
- [ ] **`nd500-cc` cannot link on the host.** The link step adds `/lib/crt0.o`
      (`STARTNAME`, `cc.c:159-161`), `-e start` (`:843-845`) and `-lc` (`:871`); there is
      no ND-500 `crt0.o` or libc in this repository, so `nd500-cc t.c -o t` stops with
      "ld: /lib/crt0.o: cannot open". This is correct for the native NDIX `cc`, which is
      built from the same `cc.c`. *Safe* only via `-DSTARTNAME=...` in the driver Makefile;
      keep `cc.c` identical to the NDIX copy. Nothing in NDIX links through `nd500-cc`.
- [ ] **Nothing creates `bin/cc`**, yet `tests/1_compiler/run_tests.sh:25` and
      `examples/04-c-math/Makefile:16-18` use `bin/cc` (and the 04 Makefile `bin/cc1`,
      `bin/cc2`). They exist only as untracked local symlinks. `run_tests.sh` also passes
      `-B"$BIN_DIR"/` (`:80`, `:94`), which makes the driver look for `cpp`, `cc1`, `cc2`
      under that prefix, so switching to `nd500-cc` also means dropping `-B`. *Safe.*
- [ ] **`make test` runs only `tests/tools/run_tests.sh`** (`Makefile:151-153`); the
      compiler, `asm_generated` and map-file tests run only by hand. Adding the map-file
      tests today would fail on tests 5 and 7 (see below). *Safe.*
- [ ] **CI never fails on a test failure.** `.github/workflows/tests.yml` sets
      `continue-on-error: true` on lines 33, 39, 50 and 72. *Safe*, but CI goes red on
      every test that fails today once it is removed.
- [ ] **libnrf and libdesc tests read sample files from absolute paths**
      (`src/lib/nrf/Makefile:15`, `src/lib/desc/Makefile:14`). Copy the two samples into
      the repository as fixtures, or read the paths from environment variables. *Safe.*
- [ ] **Two header comments cite files by Windows drive path**
      (`src/include/nrf_utils.h:8-9`, `src/include/nd500/nrf.h:4-5`). Name them the way
      `src/include/desc_utils.h:7-8` does. *Safe*, comment only.
- [ ] **Stale Makefile text.** `Makefile:36` and `:42` say libnrf and libdesc are not used
      by any tool (nd500-dump and nd500-dis link them); `make help` lists the tools
      without gentest, mkfs, mkproto (`:188`) and without mkfs, mkproto (`:202`). *Safe.*
- [ ] **`make install` does not install `nd500-gentest`** (`Makefile:113-130`). Decide
      whether it should. *Safe.*
- [ ] **The test programs `src/lib/nrf/nrf_test` and `src/lib/desc/desc_test` are not
      ignored by git.** Add them to `.gitignore`. *Safe.*

## Test scripts and example Makefiles

- [ ] **Map-file tests 5 and 7 fail (run).** Test 7
      (`tests/assembler/map_files/run_tests.sh:155`) expects `name:line -> octal` with
      nothing after it; fix the test's pattern, not the assembler, because nd500x reads
      the current `(T) -> 000000  # TEXT - label` format. Test 5 expects no map after an
      assembly error, but `test5_error.s` assembles without error, so the input needs a
      real error.
- [ ] **`tests/tools/test_disassembler.sh:18` uses `bin/aoutdump`**, which is no longer
      built (now `nd500-dump`). Nothing runs this script.
- [ ] **`tests/tools/test_gentest.sh:55` reads its JSON from an absolute path on one
      machine**, and its second argument is out of date. Nothing runs this script.
- [ ] **`examples/04-c-math/Makefile`.** `install-pcc` (`:132-137`) runs `sudo ln -sf ...
      /lib/pcc1`, which is not needed (pass paths are compiled in); `make clean` (`:175`)
      deletes the tracked `math.s` (`ASM_SRC`, `:24`) and `math.o`, which nd500x
      `test/test_relocations.sh:17` loads; the header comment (`:3-10`) and `help`
      (`:179-199`) are stale.
- [ ] **`examples/05-c-kernel/Makefile` lines 3, 6 and 50 say `-i` gives OMAGIC 0407**;
      it gives IMAGIC 0411 (`src/nd500-ld/ld.c:1372`). Comment only.

## NRF library

- [ ] **`nrf_reconstruct()` limits are documented wrongly.** `src/include/nrf_utils.h:46-47`
      lists ADI, APA and ADA as applied for real; the code approximates ADI
      (`src/lib/nrf/nrf_utils.c:422-436`) and does not implement APA/ADA (`:438-446`).
      REF/DRF/LRF add to `unhandled_count` only in FMO mode (`:350-366`), so a file whose
      only gap is unresolved references gets no CAUTION line in nd500-dis. Fix the header
      text and count REF/DRF/LRF. *Safe:* only nd500-dis and nd500-dump use libnrf.
