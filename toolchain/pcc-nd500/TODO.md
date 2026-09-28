# TODO

Open work. Each item was checked against the source on 28-SEP-2026; nothing here was
built or run unless the item says so. When an item is done, delete it and put any lasting
finding in the code comment or document it belongs to.

## Build and install

- [ ] `make test` (`Makefile:151-153`) runs only `tests/tools/run_tests.sh`. The compiler
      tests in `tests/1_compiler/`, the assembler tests in `tests/asm_generated/` and the
      map-file tests in `tests/assembler/map_files/` are run only by hand.
- [ ] CI never fails on a test failure: `.github/workflows/tests.yml` sets
      `continue-on-error: true` on "Run toolchain tests" (line 33), "Build examples"
      (line 39), "Generate test summary" (line 50) and "Upload test results" (line 72).
- [ ] Nothing creates `bin/cc`, yet `tests/1_compiler/run_tests.sh:23` and
      `examples/04-c-math/Makefile:16` call it. It exists only as an untracked local
      symlink to `nd500-cc`; `.gitignore` lists it under "Legacy symlinks (will be recreated)",
      but no Makefile does that. On a fresh clone both fail. Point them at
      `bin/nd500-cc` or add the symlink to the build.
- [ ] `src/lib/nrf/Makefile:15` (`NRF_SAMPLE`) and `src/lib/desc/Makefile:14`
      (`DESC_SAMPLE`) point to absolute paths on one developer machine. Copy the two
      sample files (`nd-500-apf-lib-e.nrf` and `description-file.desc`) into the
      repository as regression fixtures, or read the paths from environment variables.
- [ ] `src/include/nrf_utils.h:8-9` and `src/include/nd500/nrf.h:4-5` cite the NRF format
      documents by `E:\` path. Name them as `src/include/desc_utils.h:7-8` does
      ("NDInsight repository, SINTRAN/File-Formats/...").
- [ ] `Makefile:36` and `Makefile:42` say libnrf and libdesc are "not yet wired into a
      tool", but `src/nd500-dump/Makefile:6` links `-lnrf -ldesc` and
      `src/nd500-dis/Makefile:5` links `-lnrf`. Fix the two comments.
- [ ] `make help` is out of date: `Makefile:188` lists the tools without nd500-gentest,
      nd500-mkfs and nd500-mkproto; `Makefile:202` lists gentest but not mkfs and mkproto.
- [ ] `make install` (`Makefile:113-130`) installs 13 programs but not `nd500-gentest`.
      Decide whether it should.

## Compiler driver

- [ ] An installed `nd500-cc` still runs its passes from the repository `bin/`:
      `src/compiler/driver/Makefile:9-16` compiles `-DPASS1NAME=\"$(BINDIR)/...\"` and
      friends, with `BINDIR` defaulting to the repository `bin/`, and `make install` does
      not rebuild the driver. Work-around today: `-B<prefix>` at run time.
- [ ] The driver's link step adds `/lib/crt0.o` (`STARTNAME`,
      `src/compiler/driver/cc.c:159-161`) and `-lc` (`cc.c:871`). There is no ND-500
      `crt0.o` or `libc` in this repository, so `nd500-cc prog.c -o prog` cannot link on
      the host.

## Assembler

- [ ] `src/nd500-as/pass2.c:549` and `:558` print a `[MAP-DEBUG]` line to stderr for
      every map entry whenever a map file is written (`-am` or the map environment
      variables; the block is guarded by `if (mapflag && mapfd)` at `pass2.c:475`). No
      debug flag is needed to trigger them. Remove them or put them under `#ifdef DEBUG`
      like the `TRACE` calls next to them.
- [ ] Map files: when the `.s` contains a `.file` directive (the compiler emits one,
      `src/compiler/cc2/rdic.c:280-282`), assembly-line entries are written with the C
      file name and the `.s` line number (`pass2.c:545`,
      `map_filename = c_source_file ? c_source_file : infilename`). Decide whether those
      entries should name the `.s` file instead.
- [ ] Check the C line numbers taken from N_SLINE stabs (`scan_stabs_for_c_lines()`,
      `src/nd500-as/pass2.c:60`). The untracked `examples/05-c-kernel/kernel.map` has
      `kernel.c:23297`; 23297 is 0x5B01, the byte swap of 0x015B = 347, and `kernel.c`
      has 347 lines. That map is from an older build; not re-run with the current code.
- [ ] Stab symbol entries are written in host byte order: `mk_stab_table()` fills a
      `struct nlist_ondisk` and writes it with a raw `fwrite()`
      (`src/nd500-as/stab.c:286-297`) instead of `aout_pack_nlist()`. All other a.out
      metadata is big-endian. Not checked what ld and nd500-dump then show for stabs.
- [ ] `v_str_cvt()` case `T_S_INT` (`src/nd500-as/arithmetic.c:592-605`) reads the bytes
      of an `int` in host memory order, so it assumes a little-endian host. Rewrite with
      shifts on the value (see `PORTING.md`).

## Linker and tools (found by reading the source; none of these was run)

- [ ] `nd500-ld -l<name>`: `getfile()` writes into string literals
      (`src/nd500-ld/ld.c:2323-2334`, `"/usr/lib/libxxx..."` and
      `"/usr/local/lib/libxxx..."`). The Makefile builds with `-g -w` and nothing makes
      literals writable, so `-l` is expected to crash. Copy into char arrays.
- [ ] `nd500-ld` prints `[DEBUG] load2td: ...` lines to stderr with no debug guard
      (`src/nd500-ld/ld.c:1740`, `:1745`, `:1759`). Remove them or put them under
      `#ifdef DEBUG`.
- [ ] `src/include/aout_utils.h:67-70` says `aout_has_undefined_externals()` excludes
      common symbols; the function counts every `N_UNDF|N_EXT` symbol, commons included
      (`src/lib/aout/aout_utils.c:94-100`). Fix the header comment.
- [ ] `src/nd500-dis/nd500_instructions.h:23` says "538 total variants"; the table has
      1078 rows. The comment is written by `nd500-opcodes -f disasm`; fix it there.
- [ ] `nd500-symorder`: the order list is read into `order[SPACE]` with `SPACE` 100
      (`src/nd500-symorder/nd500-symorder.c:44,51`) and the read loop at line 89 has no
      bound check. More than 100 lines overflows the array.
- [ ] `nd500-symorder` has no relocation handling. Relocation records refer to symbols by
      table index, so reordering a file that has relocations makes them point at the
      wrong symbols. Refuse such files or renumber the relocations.
- [ ] `nd500-splitseg` usage text (`src/nd500-splitseg/nd500-splitseg.c:320`) says the
      input must be OMAGIC; the tool accepts OMAGIC and IMAGIC (line 47), and
      `nd500-ld -i` produces IMAGIC.
- [ ] `nd500-opcodes -f c`: the array is declared with `count_instructions()`
      (`src/nd500-opcodes/nd500-opcodes.c:1723`), which does not count register variants
      (lines 1189-1197), but the C output loop writes four entries per register variant
      (lines 1878-1885). The declared size is smaller than the number of initializers.
- [ ] `nd500-dis`: the fixed 4-byte first-operand list (`src/nd500-dis/nd500-dis.c:1334-1338`:
      call, callg, init, entm, entf) does not include `entfn`, whose first operand is
      `O_DIR + O_WS` like `entf` (`src/nd500-as/oprndtab.h:348-353`). Effect on output
      not checked.
- [ ] `nd500-gentest` writes a non-ASCII arrow into generated `.s` comments
      (`src/nd500-gentest/nd500-gentest.c:418,421,432`), and writes register operands as
      `w%d` (lines 124, 130, 139, 195, 432), e.g. `w4 <op> w3` with a w-register as
      source. `bin/nd500-as` rejects `w4 := w2` with
      "too few operands" (tested 28-SEP-2026); the source register must be written `r3`.
      The comment at lines 410-411 says register-to-register moves crash nd500-as; they
      assemble when written `w4 := r2`.

## Test scripts and example Makefiles

- [ ] `tests/assembler/map_files/run_tests.sh:155` (test 7) expects map lines of the form
      `name:line -> octal` and nothing after. `pass2.c:551,560` writes
      `name:line (T) -> 000000  # TEXT ...`, so test 7 should fail. Not run.
- [ ] `tests/tools/test_disassembler.sh:13` uses `bin/aoutdump`, which is no longer built
      (now `nd500-dump`).
- [ ] `tests/tools/test_gentest.sh:54` reads its JSON input from an absolute path on one developer machine.
- [ ] `tests/run_tests.sh:60` runs `../src/cc`, which does not exist.
- [ ] `examples/04-c-math/Makefile:132-138` has an `install-pcc` target that runs
      `sudo ln -sf ... /lib/pcc1`; not needed since the pass paths are compiled in.
      `make clean` there (line 175) deletes `math.s` (`ASM_SRC`, line 24), which is
      tracked.
- [ ] `examples/05-c-kernel/Makefile:50` says `-i` gives OMAGIC 0407; it gives IMAGIC
      (`src/nd500-ld/ld.c:1372`).

## NRF and DESC libraries

- [ ] DESC fields not yet verified and therefore not exposed
      (`src/include/nd500/desc.h:72-76`): Process Entry internals beyond its first byte,
      the whole Symbol Entry layout, and the bit meanings of the segment-entry flags word
      at byte 60.
- [ ] `nrf_reconstruct()` limits (`src/include/nrf_utils.h:29-46`): REF/DRF/LRF bytes are
      left zero (no symbol resolution); MIS ADD/SUB/MUL/DIV symbol arithmetic is skipped;
      a REP around a compound group is not expanded; LBB/LMB entries are skipped; IHB
      does not stop reconstruction. `nd500-dis` prints a CAUTION line when
      `unhandled_count > 0` (`src/nd500-dis/nd500-dis.c:2277-2279`) but does not mark
      which bytes are affected.

## Documentation

- [ ] No documents exist for `nd500-mkfs`, `nd500-mkproto`, the `nd500-as` options, or
      the `nd500-cc`/`nd500-cpp`/`nd500-cc1`/`nd500-cc2` options. Usage is only in source:
      `src/nd500-mkfs/nd500-mkfs.c:18`, `src/nd500-mkproto/nd500-mkproto.c:19`,
      `src/nd500-as/as.c` `argprocess()`, `src/compiler/driver/cc.c` option switch.
