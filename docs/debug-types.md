# Types for the debugger (planc -g, ND-100 and ND-500)

`planc -g --target 100` writes, for every data-element of a module and every named local of a
routine, a text that says what the value is and how it lies in memory. The front end makes it
from its own layout (`dbg_type_of` in `src/planc/fe/lower.c`: `fe_sym.offset` and `size`, the
element table of the layout, `fe_bytes_pad`), the ND-100 back end writes it into the stab
(`0x26` for a data-element, `0x80` for a local, `src/planc/be-nd100/emit100.c`), and `aout2brf -S`
copies it unchanged into the `GLOBAL` and `LOCAL` lines of the source map. nd100x reads memory
by it (`add_typed_variable` in its `src/debugger/debugger.c`): arrays and records open in the
Locals and Globals views to their elements and components.

## The text

| Text | What it is |
|---|---|
| `word`, `byte`, `N bytes` | a simple value of 2, 1 or N bytes |
| `bits(FIRST:WIDTH)` | a component of a RECORD PACKED: WIDTH bits of the word at its offset, the lowest one bit FIRST, counted from the bottom bit (0) |
| `{SIZE;NAME@OFF:TYPE,...}` | a record of SIZE bytes; each component OFF bytes from its start |
| `TYPE(LO:HI)` | an array of one dimension, the element of the lowest index first |
| `TYPE(LO:HI)+1` | the same, with the first element in the second byte of the first word: BYTES with an odd lowest index (`fe_bytes_pad`) |
| `TYPE(LO2:HI2)(LO1:HI1)` | an array of two dimensions, `m(LO1:HI1,LO2:HI2)`: the last group is the FIRST dimension, its element a row; rows lie one behind the other, the last index counting fastest (`data-patterns.md` 2.15, `record-patterns.md` 2.2). With `+1` behind it: BYTES whose lowest index, counted as `LO1 * (HI2 - LO2 + 1) + LO2`, is odd (`fe_bytes_pad`) |
| `TYPE(LO3:HI3)(LO2:HI2)(LO1:HI1)` | an array of three dimensions, `c(LO1:HI1,LO2:HI2,LO3:HI3)`, read the same way: the last group the first dimension, its element the array of the two groups before it; the last index counts fastest (probe DA3D, PLANC-500 G and PLANC-100 F). No text for more than three dimensions, nor for BYTES of three on the ND-100 |
| `bit(LO:HI)+F` | BOOLEAN ARRAY PACKED: element i is bit `F + (i - LO)` counted from the TOP bit of the array's first byte (bit 0 the top bit of byte 0, bit 8 the top bit of byte 1); F is the bit of LO (`fe_bit_element` in `src/planc/fe/layout.inc`, measured with PKL1, PKM9) |
| `at TYPE` | a pointer: one word, the WORD address of a TYPE; NIL is 0 (`record-patterns.md` 1.1, 1.4). It opens to one child, `IND`, the value it points at |
| `at ^K` | a pointer to the record it is a component of (K = 1), or to the record K - 1 records further out: `node POINTER : next` inside `node` is `at ^1`, so a record that points at itself has a text of its own size |
| `desc TYPE` | a parameter that is an array or BYTES: three words, the WORD address index 0 would have, the lowest and the highest index (`docs/be-nd100/data-patterns.md` 2.4) |
| `desc bit` | a BOOLEAN ARRAY PACKED parameter, ND-100 only: three words, the WORD address of the word whose top bit is index 0, the lowest and the highest index; element i is bit i counted from that top bit (word i / 16, bit i % 16). Measured on the real PLANC-100 F (probes DBK1, DBP1: the callee takes the word by `SAD ZIN SHR 4` and the bit by `SHD ZIN SHR 14`; `cnt(fb)` with `fb(1:20)` passes fb's own word, 1, 20). Opened only for a lowest index of 0 and up (a negative one was not measured) |
| `ptr TYPE(LO:HI)` | an array declared inside a routine: one frame word that holds the WORD address index 0 would have |
| `ref TYPE` | a record parameter: one word that holds the WORD address of the record |
| `real N` | a REAL in the machine's own float format, N bytes: `real 6` the REAL of PLANC-100 (three words), `real 4` and `real 8` the REAL and REAL8 of PLANC-500. A REAL8 of the ND-100 is refused by the compiler (BUGS.md nd100 D45) and has no text |

## The ND-500

`planc -g --target 500` writes the same texts (the back end puts them in the stabs, `ndlink -m` copies
them into the `GLOBAL` and `LOCAL` lines of the map, nd500x reads memory by them in
`map_add_typed`, its `src/debugger/dap_adapter.c`). Where the two machines differ:

- a word is 4 bytes and an address is a BYTE address. `desc TYPE` is three 32-bit words: the BYTE
  address index 0 would have, the lowest and the highest index; `ref TYPE` is one 32-bit word that
  holds the BYTE address of the record. Measured on the listings of the real PLANC-500 G
  (`docs/be-nd500/code-patterns.md` 1.5 and 3.4, probes GEN08 and GEN35): `BY BMOVE descriptor,R.24B:S,14B`
  for an array, `W2 =: R.24B:S` with the address for a record.
- an array or BYTES declared inside a routine lies in the frame itself, its lowest index first
  (GEN35: `loc(1:4)` at B.24B, passed on as `B.20B`, 1, 4), so it has the text of an array of the
  module; there is no `ptr`.
- BYTES never has an unused byte in front of it (`fe_bytes_pad` is the ND-100's), so there is no `+1`.

## REAL

The value shown is the exact decimal of the bits, worked out with whole numbers (a sum of digits in
base 10^9), never through a host float: the value is a whole number times a power of two, and a
negative power of two 2^-k is 5^k / 10^k, so the decimal has at most k digits behind the point.
The bit layouts are those of the emulators' own float code:

- ND-500 (nd500x `src/cpu/float_exact.h`, from ND-05.009.4 7.2.5 and 7.2.6): the sign, a 9-bit
  exponent with bias 256, then 22 (REAL) or 54 (REAL8) mantissa bits behind an implicit 1; value =
  +/- 0.1mmm... * 2^(e - 256); exponent 0 is exactly zero. Shown by `nd500_fx_text`.
- ND-100 (nd100x `src/cpu/float.c`, `mkfp48`): word 0 the sign (bit 15) and the exponent (bias
  16384), words 1 and 2 a mantissa m of 32 bits; value = +/- m / 2^32 * 2^(e - 16384); m = 0 is
  zero. Shown by `float48_text`.

The text is written out (`-1.5`, `0.0999999940395355224609375`, the REAL nearest 0.1 on the
ND-500). What is lost: a value with more than 40 significant digits shows its first 40, CUT (not
rounded), and `...` behind them (`0.8333333333333333425851918718763045035302...` for the REAL8
2.5 / 3.0); a value whose power of ten is below -20 or 40 and up is written `d.ddd...e+N`
(`5.948657475401129076232271243478769037937...e+4931`, the largest ND-100 REAL). The bits
themselves are always there: the variable's memory reference is its address.

A component of a record lies OFF bytes from the record's start. For BYTES with an odd lowest index
inside a record, OFF is the byte of the lowest index (the unused byte lies in front of it,
`layout_record` in `src/planc/fe/layout.inc`, probe DRD10), so a component has no `+1`. A variant (a
record with a base record) is written like any record: the components of its base come first, at
the offsets the layout gave them (`record_make_fields` in `src/planc/fe/parse.c`; probes DBV1, DBV2: the
real PLANC-100 F program printed the values the debugger shows, and `SIZE(bus)` 6).

`ptr` and `desc` of an array of two dimensions hold the address for index (0,0); a row of such an
array is shown from its first element on, so the debugger adds `LO2 * (bytes of an element)` to
get the place of row 0.

Element k of an array lies at byte `2 * (address for index 0) + k * (bytes of an element)`;
byte 0 of a word is its high byte. For BYTES that is the rule of `data-patterns.md` 2.7 ("the
byte of index k is byte k counted from the address word").

## Radix

Every whole number the debuggers of nd100x and nd500x show - variable values, array elements,
registers, addresses in values ("at", "@", "record at"), frame names ("NAME +OFFSET @ADDRESS"),
evaluate results, the stop text, logpoint `{NAME}` values - is written in one radix. The default
is octal, as the real ND tools print numbers (measured: PLANC-500 trap text
`AT ADDR. 01000337725B`, ND-500 monitor `L 1000001522B`, ND-100 `PC=037613`).

| radix | ND-100 (nd100x) | ND-500 (nd500x) |
|---|---|---|
| octal (default) | digits and `B`, zero-filled to the width the ND-100 prints: a word 6 digits (`177773B`), a byte 3 (`141B`) | digits and `B`, no leading zeros, as the ND-500 monitor prints (`37777777773B`) |
| decimal | plain, signed where the value is signed (`-5`) | the same |
| hex | digits and `H`, zero-filled (a word 4 digits), `0` in front when the first digit is a letter (`0FFFBH`) | digits and `H`, no leading zeros, `0` in front of a letter (`0FFFFFFFBH`) |

Where the real tools differ: the PLANC-500 trap text fills an address to 11 digits, the ND-500
monitor does not; nd500x follows the monitor for every number. Octal and hex show the bits, so an
INTEGER -5 is `177773B` on the ND-100; decimal shows it signed. A register is unsigned in every
radix.

Not in the radix: a REAL (always decimal, above); index bounds and element names (`(1:10)`,
`[3]`), which are written as in the program; the bit and level numbers in the status and level
views (`Ring[0]`, the STS flags); the bytes of a value of another size on the ND-500 (`0x...`, its
bytes as they lie); the disassembly; `memoryReference` and the other DAP ids, which are not shown
text.

The radix is chosen four ways:

- the launch or attach argument `"radix": "octal" | "decimal" | "hex"` (an unknown word fails the
  request); the VS Code setting `ndlang.debug.radix` sends it for both machines, in the attach of
  a PLANC session and in the launch of an NPL session (`radix` in launch.json wins over the
  setting; `nplDebugRadix` in `vscode-npl/src/tasks.ts`);
- the custom DAP request `setRadix {"radix": ...}` (success with an empty body, or a failure for
  an unknown word); the MCP tool `debug_set_radix` sends it;
- the debug-console command `radix octal|decimal|hex` (an evaluate request with context `repl`;
  `radix` alone reports the radix); the VS Code command "NDL: debugger radix" sends it;
- a variables or evaluate request with `format: {"hex": true}` (VS Code "View as hex") is answered
  in hex, the session keeping its radix. Both emulators say `supportsValueFormattingOptions`.

After a switch the emulator sends the `invalidated` event (areas `variables`, `stacks`), and VS
Code asks for the views again. A number typed into setVariable or evaluate may be written `22B`,
`12H`, `0x12`, `022` (octal) or `18`.

Checked: `tests/nd100debug/dap_lib.js` `checkRadixes`, run by `planc_dap_100` and `planc_dap_500`
at their first stop: every variable two levels deep and every frame name read in octal, decimal
and hex must say the same values, the switches go through setRadix and the console command, an
unknown radix is refused, `format: {"hex": true}` gives the hex text for one request. nd500x
`test/test_dap_adapter.c` `test_radix` checks the forms of one value in the three radixes.

The ND-500 double registers D1-D4 (the Float scope, and `regs` in the monitor) are a REAL8 made of
E:A and are shown as the exact decimal of their bits (`nd500_fx_text`), as a REAL8 variable is:
E1:A1 = 3F499999 9999999A hex is `0.07187500000000000138777878078144567552953...` (a host `%f`
gave `0.071875`). Checked: nd500x `test/test_dap_adapter.c` (D1 against the E1 and A1 rows of
the same scope), `test/test_monitor_radix.c`.

### The emulators' own console output

The same forms (one shared text: nd100x `src/ndlib/nd_radix.h` `nd_num_text`, used by the
debugger and the shell; nd500x `src/machine/debug_api.c` `nd500_num_text`, used by the DAP adapter
and the monitor) are used for the numbers the emulators print on their console:

| output | default | switched by | checked by |
|---|---|---|---|
| nd100x shell (`--monitor`): `SHOW-REGISTERS`, "Starting at", "Loaded. Action= ... P set to" | octal (`177773B`; was `0o177773`) | `--radix=octal\|decimal\|hex`, shell command `RADIX [OCTAL\|DECIMAL\|HEX]` (`RA`) | nd100x `tests/test_shell.c` `test_radix` |
| nd500x monitor: `regs`, the echo of `set`, the dumps `m`, `mp`, `m!` (address and bytes), `status` | octal (`1000437234B`, bytes `110 105`; was `0x08023E9C`, `48 45`) | `--radix octal\|decimal\|hex`, `set radix ...` | nd500x `test/test_monitor_radix.c` |

Nothing parses these lines (searched 2026-11-23 in nd-lang `tools/`, `tests/`, `src/planc/run`,
`vscode-npl`, and in the tests and tools of nd100x and nd500x), so the default became octal. Kept
as they were, because something reads them or because they are not changed yet:

- the nd100x `-t` trace line (`cpu.c`, `%06o` without `B`): read by nd-lang
  `tools/oracle/nd100-diff/trace-model-check.py` and nd100x `tests/test_fpp32_instr.py`;
- the nd500x run markers `-- NAME placed (... start 0x...)`, `-- program exited (N instructions)`
  and the `[STOP]` / `[TRAP]` lines: read by `tools/oracle/planc500-oracle.sh` and
  `tests/common/nd500log.h` (the text, and the decimal instruction count);
- in nd500x, the numbers typed to the monitor and the operands in the disassembly still follow
  the input radix, decimal by default (`--radix` and `set radix` switch both it and the printed
  radix); the other monitor commands (`bp`, `wp`, `showmmu`, `stackframe`, `msym`, `memmap`, ...)
  still print `0x...`; the nd100x screen menu and the CPU log lines still print `%06o` and
  `0x...`.

## What has no text yet

A data-element or local whose type has a part below gets the old text (its size only) or no
line at all; nothing is guessed:

- arrays of more than three dimensions: the front end keeps their bounds (`FE_MAX_BOUNDS`), but
  the order of their elements in memory is measured for three only (probe DA3D: the last index
  counts fastest on PLANC-500 G and PLANC-100 F); BYTES of three dimensions on the ND-100: whether
  an unused byte lies in front of them was not measured;
- a pointer to an array or to BYTES: its three words are now measured on both machines - the
  descriptor (the address index 0 would have, the lowest and the highest index) and NIL when
  the FIRST word is 0 (ND-100: probe DBP1 on PLANC-100 F, `LDT address; STF I ap` stores the
  three words, `NIL =: an` is `STZ I an`, one word; ND-500: `docs/be-nd500/code-patterns.md`
  7.4, probe BE20 line 51 `W TEST ap` for `ap = NIL`). No text yet, because no program of ours
  can hold one to test it on: our ND-100 back end refuses `ADDR ia =: ap` ("arithmetic on
  32-bit values"), and on the ND-500 the real program of DBP1 did not run (BUGS.md P5);
  shown by its size;
- a BOOLEAN ARRAY PACKED parameter on the ND-500: the first descriptor word the real compiler
  passes (`W2 := #DCLC++...`, probe PKA01) is not resolved by its listing; no line. On the
  ND-100 it is `desc bit` (above);
- BYTES ARRAY parameters (two dimensions) on the ND-100: the descriptor is measured (probe
  DBP2 on PLANC-100 F: six words, the WORD address for (0,0), the lowest and highest first
  index, the length of a row, the lowest and highest second index; byte `i * row + j` counted
  from the address word - the same six as on the ND-500, probe RW03), but our ND-100 compiler
  refuses that routine heading ("not compiled yet: a routine with this kind of heading",
  `lay_out_signature` in `src/planc/fe/lower.c`), so there is no program to show it in.

A component of a RECORD PACKED is shown without its sign: `bits` is the bits as they are.

## Checked

ND-500: `tests/nd500debug/planc_dap_views_test.js` (ctest `planc_dap_views_*_500`): BE35 (records,
arrays of records, the record parameter R of GETV at the address of R1 and of RA(3), the array of
records LA in a frame), BE14 (RECORD PACKED, BYTES of the module, the BYTES NM and SH in a frame),
DBN1 (a routine inside a routine inside a routine sees the names of both routines around it; a
two-dimension array GRID in a frame, row by row), DA3E (an array of three dimensions in the module,
`4 bytes(1:3)(0:2)(0:1)`, opened down to its elements), DA3D (the same CUBE filled by the program through three indexes, every element against the real print),
DBR1 (an INTEGER ARRAY part and BYTES as parameters through their descriptors, a record parameter,
an array and BYTES in a frame, REAL and REAL8 of the module and of a routine: each REAL against the
exact decimal of the bits `readMemory` gives and against the print). Every element of a simple
array is read back with `readMemory` too.

ND-100:

`tests/nd100debug/planc_dap_views_test.js` (ctest `planc_dap_views_*_100`) stops each probe on a line
and compares every value shown with the source and the real program's print, and every array
element with `readMemory`: DA3, BE14, DR3 (one dimension, records, descriptors), DM1 (two
dimensions in the module, an array of pointers), LV3 (two dimensions and BYTES inside a routine),
DA10 (BYTES of two dimensions with the unused byte), DA3D (an INTEGER array of three dimensions in the module, filled through three indexes), PKN7 (rows of bits), DRD10 (BYTES with an odd
lowest index in a record), DBV1 and DBV2 (variants, pointers in the module and in a routine,
`at ^1`, NIL), RH01 (REAL in a routine and in the module, each against the three words
`readMemory` gives and the print), DBK1 (a BOOLEAN ARRAY PACKED parameter, `desc bit`: every bit
against `readMemory` at the word its descriptor names, which must be the word of the array passed).
