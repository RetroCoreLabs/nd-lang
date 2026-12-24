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
  only used pages exist on disk. `ndlink` writes this **sparse B01 layout** today, the same
  offsets B01 writes, so the file can be compared byte for byte with the real one
  (`docs/ndlink/measurements.md` section 1). B01 writes this layout at CLOSE; the **compressed**
  layout is made afterwards by the service program's COMPRESS command (areas packed after the
  header, each on a 2048-byte page). `ndlink --compress` writes that one, byte-equal to what
  COMPRESS made on lane 2 but for the LINKLOCK (`docs/ndlink/measurements.md` section 15).
- Debug and link info: empty areas in the first milestone (sizes 0); the symbol table goes into
  the link info area in a later step, following Appendix G.

## 6. The `a.out -> NRF` converter (the second oracle)

`ndlink --emit-nrf x.o -o x.nrf` writes the model back out as an NRF program: `BEG` (language
from an option, PLANC = 2), `PMO`/`DMO`, `LDI`/`LDN` for bytes, `DEF`/`DDF` for globals, `REF`
for externals, `APA`/`ADA` for base-relative words, `MSA` for the entry, `END` with checksum,
`EOF`. This lets the **real** ND Linker B01 link objects produced by our compiler - the tightest
possible proof that our object is well formed - and lets `ndlink`'s own NRF reader be tested by
round-trip (`a.out -> NRF -> model` equals `a.out -> model`).

**Why the converter is in `ndlink` and not an NRF option of `nd500-as`** (evaluated 2026-10-13, the
same for BRF and `nd100-as`). An assembler would have the same gap the converter has: the a.out
loses the order of the groups and the kind of an outside name (REF or DRF, `aout-object-order.md`
section 3), and the assembly text says neither. The compiler's marks (`ndref_`, `nddrf_`,
`planc_syncN`) are needed whichever tool reads them. The two assemblers also live in other
repositories and need an install after each change. Not measured: how hard an NRF writer in
`nd500-as` would be. Revisit if this converter proves too awkward.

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
5. ND-100: BRF reader and `:PROG` writer, built 2026-12-24 as `ndlink --prog` (`src/ndtools/ndlink/prog.h`; rules and
   evidence in `docs/measurements/ndlink-prog-nd100-2026-12-24.md`; open parts BUGS.md F7a to F7d). Not built: the
   a.out16 reader (objects go through `aout2brf` first), two-bank programs, COMMON.

## Corrections from measurements (2026-10-11)

`docs/ndlink/measurements.md` holds what was measured on the real ND Linker B01 while step 1
was built. Where this design differs, the measurement holds: the header FLAGS value, the place
of the segment-1 descriptor, both segments being logical segment 1 with loading from byte 4,
data rounded up to four before every module, the range of the END checksum, and the fact that
NRF cannot be turned into a link model before bytes are placed (the loader places bytes as it
reads; only undefined references wait). The a.out object format of `nd500-as` is in section 12
of that file. Open points are in `BUGS.md` under "ndlink".

## 10. The method as built (2026-10-12)

Sections 2 to 6 above are the first design. This section says what `src/ndtools/ndlink` does today,
read from the code; the reasons against the other methods are in `docs/algorithms.md`
section 10.

**No link model.** There is no list of sections, symbols and fixups that is built first and
laid out afterwards. `link.c:exec_group` carries out each NRF group the moment it is read,
straight into two byte arrays (`struct area`: the program segment and the data segment), with
the three pointers PP, DP and XP of the manual. A second array per segment, `pending`, marks
the bytes that still wait for a symbol.

**Symbols and open references.**

- `struct symbol` in one growing array; `find_symbol` compares length and bytes, from the
  start of the array each time (linear).
- A `REF` or `DRF` to a name that is not defined yet makes a `struct fixup` (segment, offset,
  number of bytes, the number to add) and counts up `waiting` on the symbol.
- `define_symbol` walks the fixup list when the definition arrives and fills every waiting
  field (`fill_reference`: the number to add plus the symbol's value, most significant byte
  first). A second definition of a name stops the link.
- References still open do not stop `ndl_close`: the domain is written "insufficiently
  loaded", as the real linker writes it, with one entry per waiting place in the link
  information; the command lists them and ends with status 2 (`BUGS.md` A11).

**One file** (`ndl_load`): groups outside a module may only be messages, the fast load
vector, or the end of the file. A `BEG` starts `do_module`, which first reads the module's
`LIB` groups without loading anything: with `LIB` groups and none of their names wanted, the
module is skipped (`skip_module`); otherwise the data address is rounded up to four and the
groups are carried out up to `END`, whose checksum is checked.

**A library with a fast load vector** (`load_by_vector`):

```mermaid
flowchart TB
    S["start of a pass"]:::ours --> E{"next entry<br/>of the vector"}:::run
    E -->|"end mark: the number -1"| W{"a module was loaded in this pass<br/>AND any name of the table<br/>is still undefined?"}:::run
    E -->|"entry without a name,<br/>first pass"| M
    E -->|"entry with a name"| Q{"name referenced<br/>and not defined?"}:::run
    Q -->|"no"| E
    Q -->|"yes"| M["do_module at the entry's file offset<br/>the module is loaded whole"]:::ours
    M --> C{"name defined now?"}:::run
    C -->|"yes"| E
    C -->|"no"| X["stop: the module does not define<br/>what the vector says"]:::todo
    W -->|"yes"| S
    W -->|"no"| D["done with this library"]:::file

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
    classDef run  fill:#f1f5f9,stroke:#475569,color:#0f172a
    classDef todo fill:#f8fafc,stroke:#94a3b8,color:#475569,stroke-dasharray:5 4
```

The picture shows the passes over one library: a name is tested when its entry is reached, so
a module loaded early in a pass can make a later entry of the same pass wanted, and a further
pass is made only while something is still wanted. Files are taken in the order of the
command line (`main.c`) and each library is finished before the next file is opened, so a
name that an earlier library would define but that is first wanted by a later file stays
undefined.

**Our own objects** (`ndl_load_aout`): an a.out object from `nd500-as` is loaded as one
module. Its text and data are copied to the current load addresses (their true lengths come
from two labels the compiler writes, `aout_true_length`), its global symbols are defined, and
`aout_relocate` goes through the relocation records once: an address inside the object gets
the load address added, an outside name becomes a fixup like an NRF `REF`. `ndlib_X` is
turned back into `#X` (`aout_link_name`).

**Closing** (`ndl_close`): the data address is rounded up to four and 2000 octal bytes of
trap area are added. The command (`main.c`) then hands the result to `dom.c:dom_write`,
which writes the 4096-byte header (`dom_build_header`) and the two segments.

**Cost.** One pass over an object file; one or more over a library's vector. Each symbol
lookup and each definition walks an array from its start, so a link costs in the order of
(groups that name a symbol) times (symbols). No link was measured as slow.

**The link information** (`linkinfo.c`, since 2026-10-12). Beside `struct symbol` and
`struct fixup` the loader keeps the symbol table a second time, as ND Linker B01 has it in
its memory: `refer_to` enters one entry per waiting place (`lit_reference`), `define_symbol`
takes those out and enters the definition (`lit_define`), `RMV` and `END` take entries out
(`lit_remove`, `lit_end_module`). `ndl_close` has the area built from it (`lit_build`) and
`dom_write` puts it at 202000H. Nothing is read back from that table to decide what is
loaded. Why it has to be the real linker's memory byte for byte, and every rule with the
place it was read: `docs/ndlink/link-information-format.md`.

**What the loader does since the round of 2026-10-12 that it did not before**, each read
in `LINKER-B01:DOM` and measured with the real linker (the comment at the place has both):

- *The list at close.* A domain with undefined entries gets the four passes of the real
  linker's list routine over the table before the area is built (`lit_list`, called from
  `ndl_close`); they leave the bit DMPF in the entries of one kind, and the command prints
  the list those passes give.
- *A module that ends with the file*, reached through the fast load vector: no END work is
  done and the load address of the area in use moves once more by the bytes of the
  module's last group (`do_module`). The last module of the real PLANC-LIB is such a one.
- *The fast load vector* (`load_by_vector`): an entry without a symbol is loaded in the
  first pass; another pass is made when a module was loaded and any name of the whole
  table is still undefined; the end of the vector is the number -1.
- *LRF* is carried out as REF.
- *Table segment 0.* The two segment numbers of the real linker's own address space can
  be set (`ndl_set_linker_segments`); the default is what SINTRAN III gives, 0 and 1
  (PLAN.md Q5), which the real linker also has under nd500x since nd500x 57f6143. 2 and 3,
  what it had under nd500x before, are set for the domains kept from that time
  (`BUGS.md` N14).

**The tests cannot lose a case.** Every real domain file kept in `tests/ndlink/whole`,
`order`, `sintran` and `chat` must be named by a live line of the list of its folder
(`src/ndtools/ndlink/tests/test_lists.c`) and be judged, or named with a reason, by the test of
our whole chain (`tests/bytes/domains_nd500.c`); a line commented out names nothing, and
the tests then fail for the file by name.

**Not built** of the design above: the link model of section 2, the `--emit-nrf` converter of
section 6, the walkthrough page of section 8, and everything for the ND-100 (section 3, last
paragraph).

## 11. One object per module, and learnings from the Unix linkers (2026-12-20)

**One object per module.** PLANC-500 G writes every module of a source file as its own `BEG` ..
`END` in one NRF file. ND Linker B01 then keeps the first definition of a name that two modules
define, and the first main start address, and says so:

    *** WARNING - Redefinition of SHARED = 1000002314B ignored.
    *** WARNING - Redefinition of Main Start Address = 1000000027B ignored.

(measured on B01 under nd500x with probes `tests/oracle/dcl/EXS05` and `dcl/QR01`; the number is
the address the ignored one would have had: QR01's second MSA at `#PCLC 23B` of the module, plus
the 4 bytes the program starts at). One nd500-as object can hold only one definition of a name,
so our compiler writes one assembly text per module (`src/planc/be-nd500/emit.h`,
`ND500_OBJECT_SEPARATOR`; `planc -o OUT.s` writes `OUT.s`, `OUT.2.s` ...,
`src/planc/be-nd500/objpath.h`), each is assembled into its own object
(`tests/common/nd500objs.h`), and the objects go to `ndlink` in the order of the modules. The
loader moves the data address up to a whole word before every object, as B01 does before every
module, so the objects lie exactly as the modules of the real file.

**Learnings from the Unix linkers.** Read: the BSD `ld` of pcc-nd500
(`toolchain/nd500/pcc-nd500/src/nd500-ld/ld.c`), the classic two-pass design.

| BSD ld does | We take it? | Why |
|---|---|---|
| Pass 1 builds the symbol table; the first definition of a name takes the slot | Yes | B01 does the same: the first definition counts |
| A second, different definition of a name is the error "multiply defined" | No: a warning, and the first stays | B01 warns and goes on (text above); ND behaviour decides |
| Objects are laid out in the order of the command line, each one's data rounded up | Yes | Matches B01 module by module; our objects go in module order |
| One entry point per link (`-e`, or the start of the text), not one per object | Yes, as B01's one MSA | B01 keeps the first MSA and warns about any other |
| Common symbols (undefined with a size) merged to the largest size, given room at the end | No | PLANC objects have no such symbol; NRF has no such kind in what we link |
| Archives: a table of contents (`__.SYMDEF`), members pulled while they resolve an undefined name, searched again | No | ndlink already follows B01's own library rules (section 10: fast load vector, passes) |
