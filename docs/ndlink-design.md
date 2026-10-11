# ndlink - a host linker for SINTRAN ND-500 (and later ND-100) programs

`ndlink` turns object files into a SINTRAN `:DOM` (ND-500/5000) or `:PROG` (ND-100), on the
host, linking against the **real** ND runtime libraries (`PLANC-LIB.NRF`, `PLANC-1BANK.BRF`,
...). It replaces nothing: the existing `nd500-ld`/`nd100-ld` keep producing a.out for NDIX and
nd-bsd, and the real ND Linker B01 / BRF-LINKER inside the emulators remain the **oracle** this
program is tested against.

This document is written for someone who has never seen an ND object file. The formats are
specified in `ND-860289-2-EN ND Linker User Guide and Reference Manual.md` Appendix D (NRF) and
E (DOM), digested in NDInsight `SINTRAN/File-Formats/NRF-FILE-FORMAT.md` and
`DOM-FILE-FORMAT.md`; BRF in `ND-60.066.04 ND Relocating Loader.md`. Reference code: `libnrf`,
`libdom`, `libdesc` in the `pcc-nd500` repository (readers only), `nrfdump.py` in nd500x.

## 1. The one idea you need: NRF is a program, not a table

A Unix object file is a *table*: here are the bytes, here are the symbols, here is a list of
"patch offset X with symbol Y". **NRF is a stream of instructions for a loader.** The loader
keeps three byte pointers - PP (program), DP (data), XP (a free pointer for patching) - and the
stream says things like "load these 7 bytes at the current pointer", "switch to data mode",
"here the value of symbol `#UTBY` goes, in 4 bytes", "add the data base address to the last
word", "repeat the next group 1444 octal times", "the next 2 groups form a compound; repeat it".
Symbol values are combined with arithmetic groups (`MIS ADD/SUB/MUL/DIV`). A library file is a
list of modules each guarded by a `LIB` symbol: the module loads only if that symbol is
referenced and still undefined, and a fast-load vector (`LBB`) lets the loader skip to the
modules it needs, in passes, until nothing is undefined.

So the core of `ndlink` is an **interpreter for that program** that, instead of writing bytes
into memory straight away, produces a target-independent **link model**: sections, symbols and
fixups. Everything else (a.out input, DOM output, BRF) is a reader or writer against that model.

## 2. The link model

```
object
  modules[]                 one per BEG..END; language (NRF BEG byte 2); priority
    sections: prog, data    byte arrays with a "defined" bitmap (the loader may leave holes)
    symbols[]               name, kind (prog | data | common), defined?, value, hidden ('#'),
                            lib-conditional? (LIB), remove-after? (RMV)
    fixups[]                section, offset, size (1..7 bytes, usually ADL=4), expression
    msa?                    main start address (section, offset) + language
    messages[]              MSG text to print when the module is loaded
    inhibit?                IHB seen: compile errors, refuse to produce an executable
  fastload[]                LBB entries (byte offset, symbol or unconditional)

fixup expression  ::= term (op term)*
term              ::= constant | symbol(name) | PP_base | DP_base | current_value
op                ::= + | - | * | /
```

An a.out relocation becomes `current_value + symbol + constant` (with `pcrel` as `- PP_here`);
an NRF `REF` becomes `symbol + numeric`; `APA`/`ADA` become `PP_base + n` / `DP_base + n`;
`MIS ADD/SUB/MUL/DIV` append an operation whose term is the *next* referenced symbol. The model
is rich enough for both inputs and is the only thing the DOM writer needs.

## 3. Readers

**a.out (ND-500, from `nd500-as`)** - 32-byte big-endian header, 12-byte symbols, 8-byte
relocations (`src/include/nd500/a.out.h` in pcc-nd500 is the layout and has pack/unpack
helpers). Text -> prog section, data+bss -> data section, `N_EXT` symbols -> symbols,
relocations -> fixups. Straightforward; implement first, it is the input our own compiler
produces via the assembler.

**NRF** - the loader interpreter of section 1, as `libnrf`'s `nrf_reconstruct` does but
*completing* it: symbol references produce fixups instead of zero bytes, `MIS` arithmetic is
applied, `REP` over compound groups is expanded, `LIB`/`LBB` drive conditional loading
(section 4). The group iterator from `libnrf` (control byte = 5 bits number + 3 bits NL; `LDN`
has a byte *count* and raw bytes after it - this bit the first parser got wrong, see
`HANDOFF-NRF-LDN-PARSER-BUG-2026-08-11.md`) is reused as is. Checksum (`END` with NL=2) is
verified and reported.

**a.out16 (ND-100) and BRF** - second milestone; same model, 16-bit words, BRF control numbers
from ND-60.066.04.

## 4. Resolution and library loading

The ND Linker's rule for libraries (manual 6.3.3 and the `LIB` group): a module whose `LIB`
symbol is *referenced and undefined* is loaded; otherwise skipped. `LBB` fast-load entries are
walked in passes until a pass defines nothing new. `ndlink` does the same in **passes over each
library file in command-line order**, and prints which modules it took and why (`--verbose`),
because "why did this module get pulled in" is the first question anyone asks of a linker.

After loading: every fixup's symbols must be defined, or the link fails naming them (the real
linker's "undefined entries"). The ND Linker's auto-job behaviour (CLOSE loading
`LINKER-AUTO-<lang>:JOB`) is **not** copied; the user names the libraries - the PLANC job is one
line, `SPECIAL-LOAD (SYSTEM)PLANC-LIB LIBRARY`, which is `ndlink ... -l PLANC-LIB.NRF`.

Address assignment: program and data are each laid out contiguously in load order starting at
the segment's fixed lower address (what the DOM header calls FLA; the ND Linker starts user
domains at virtual 0 in each segment, with program at `0x08000000` in the ND-500 address space -
the `nd500-dis` header shows "Program: ... at virtual 0x00000000" and entry `0x08000004`). The
exact start values and alignment are taken from a real B01 DOM and written into the writer as
named constants with the source noted.

## 5. The DOM writer

Layout per `DOM-FILE-FORMAT.md` (which is byte-verified against `dom.h` and real files):

- 4096-byte header: file header (LINKLOCK random, VERSION/REVISION = ours, FLAGS = `0xF8` for a
  SINTRAN III ND-500 root domain with a valid trap block), common part with STADDR (the MSA,
  `0x08000000 +` offset), RESTADDR `0xFFFFFFFF`, THA and the trap block, segment table at
  `0x254` (one used descriptor: program part + data part, `SEGMENT_USED` set, LB = file offset,
  SZ, FLA/FUA), language mask, name pool.
- **Trap block**: the ND Linker allocates `2000B` bytes of trap vector + trap stack at the data
  load address when the domain is closed (manual 7206) and, without `SET-TRAP-CONDITION`,
  writes OTE = MTE = CTE = 0, TEMM2 = `0x1F`, TEMM1 = `0xFFFFFA00`, THA = that area (measured on
  TRAP1-3.DOM). `ndlink` does the same by default and offers `--trap own|mother enable|disable
  NAME...` mirroring `SET-TRAP-CONDITION`.
- Areas: the uncompressed B01 layout puts debug info at `0x2000`, link info at `0x202000`,
  program at `0x402000`, data at `0x602000` (measured 2026-10-05, in `DOM-FILE-FORMAT.md`);
  only used pages exist on disk. `ndlink` writes the **compressed** layout (next area directly
  after the header) by default - it is what `COMPRESS` produces and what nd500x loads - and the
  byte comparison against the oracle is done on the *segment contents*, not file offsets.
- Debug and link info: empty areas in the first milestone (sizes 0); the symbol table goes into
  the link info area in a later step, following Appendix G.

## 6. The `a.out -> NRF` converter (the second oracle)

`ndlink --emit-nrf x.o -o x.nrf` writes the model back out as an NRF program: `BEG` (language
from an option, PLANC = 2), `PMO`/`DMO`, `LDI`/`LDN` for bytes, `DEF`/`DDF` for globals, `REF`
for externals, `APA`/`ADA` for base-relative words, `MSA` for the entry, `END` with checksum,
`EOF`. This lets the **real** ND Linker B01 link objects produced by our compiler - the tightest
possible proof that our object is well formed - and lets `ndlink`'s own NRF reader be tested by
round-trip (`a.out -> NRF -> model` equals `a.out -> model`).

## 7. Testing

Unit tests, plain C:

- Model tests: fixup expression evaluation, pass-based library resolution with hand-built
  modules.
- NRF reader: every control group from Appendix D with a hand-written byte sequence; the real
  `PLANC-LIB.NRF`, `TRAP1-3.NRF` and `HELLO-P.NRF` as fixtures (`nrfdump.py` output as the
  expected group list).
- DOM writer: header fields against `TRAP2.DOM` from the real linker (LINKLOCK excluded,
  version bytes excluded), segment bytes **identical**.
- The oracle test: `tools/oracle/planc500-oracle.sh` produces `X.NRF` and `X.DOM`; `ndlink X.NRF
  -l PLANC-LIB.NRF -o X.ndlink.dom`; compare program and data segment bytes, STADDR, trap block.
  Then run `X.ndlink.dom` under nd500x and compare `output.txt`. One fixture per corpus program.

## 8. Documentation is written in the code first

Every control number, every header field and every layout decision is a doc comment at the
point of implementation with the manual line it comes from (e.g. `/* REF, control 6: ... RM
D-? / NRF-FILE-FORMAT.md section 3 */`). The newcomer page (`docs/ndlink-walkthrough.md`,
"how one link happens, byte by byte", using `TRAP1` as the worked example) is generated from
those comments plus one hand-written narrative, and the docs site (`github-pages-docs` skill)
publishes it next to the compiler pages. A reader should be able to go from the walkthrough to
the function and find the same sentence.

## 9. Order

1. Model + a.out reader + DOM writer for a single object with no externals (a hand-written
   `nd500-as` program that exits with `MON 0B`). Run it in nd500x. Compare with the real linker.
2. NRF reader + library passes; link `TRAP1.NRF` against `PLANC-LIB.NRF`; byte-compare with
   `TRAP1.DOM`.
3. `--emit-nrf`; round-trip tests; feed our NRF to the real linker.
4. Walkthrough page and docs site.
5. ND-100: a.out16 + BRF readers, `:PROG` writer, BRF-LINKER as oracle.

## Corrections from measurements (2026-10-11)

`docs/ndlink/measurements.md` holds what was measured on the real ND Linker B01 while step 1
was built. Where this design differs, the measurement holds: the header FLAGS value, the place
of the segment-1 descriptor, both segments being logical segment 1 with loading from byte 4,
data rounded up to four before every module, the range of the END checksum, and the fact that
NRF cannot be turned into a link model before bytes are placed (the loader places bytes as it
reads; only undefined references wait). The a.out object format of `nd500-as` is in section 12
of that file. Open points are in `BUGS.md` under "ndlink".
