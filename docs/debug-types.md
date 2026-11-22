# Types for the debugger (planc -g, ND-100)

`planc -g --target 100` writes, for every data-element of a module and every named local of a
routine, a text that says what the value is and how it lies in memory. The front end makes it
from its own layout (`dbg_type_of` in `src/fe/lower.c`: `fe_sym.offset` and `size`, the
element table of the layout, `fe_bytes_pad`), the ND-100 back end writes it into the stab
(`0x26` for a data-element, `0x80` for a local, `src/be-nd100/emit100.c`), and `aout2brf -S`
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
| `bit(LO:HI)+F` | BOOLEAN ARRAY PACKED: element i is bit `F + (i - LO)` counted from the TOP bit of the array's first byte (bit 0 the top bit of byte 0, bit 8 the top bit of byte 1); F is the bit of LO (`fe_bit_element` in `src/fe/layout.inc`, measured with PKL1, PKM9) |
| `at TYPE` | a pointer: one word, the WORD address of a TYPE; NIL is 0 (`record-patterns.md` 1.1, 1.4). It opens to one child, `IND`, the value it points at |
| `at ^K` | a pointer to the record it is a component of (K = 1), or to the record K - 1 records further out: `node POINTER : next` inside `node` is `at ^1`, so a record that points at itself has a text of its own size |
| `desc TYPE` | a parameter that is an array or BYTES: three words, the WORD address index 0 would have, the lowest and the highest index (`docs/be-nd100/data-patterns.md` 2.4) |
| `ptr TYPE(LO:HI)` | an array declared inside a routine: one frame word that holds the WORD address index 0 would have |
| `ref TYPE` | a record parameter: one word that holds the WORD address of the record |

A component of a record lies OFF bytes from the record's start. For BYTES with an odd lowest index
inside a record, OFF is the byte of the lowest index (the unused byte lies in front of it,
`layout_record` in `src/fe/layout.inc`, probe DRD10), so a component has no `+1`. A variant (a
record with a base record) is written like any record: the components of its base come first, at
the offsets the layout gave them (`record_make_fields` in `src/fe/parse.c`; probes DBV1, DBV2: the
real PLANC-100 F program printed the values the debugger shows, and `SIZE(bus)` 6).

`ptr` and `desc` of an array of two dimensions hold the address for index (0,0); a row of such an
array is shown from its first element on, so the debugger adds `LO2 * (bytes of an element)` to
get the place of row 0.

Element k of an array lies at byte `2 * (address for index 0) + k * (bytes of an element)`;
byte 0 of a word is its high byte. For BYTES that is the rule of `data-patterns.md` 2.7 ("the
byte of index k is byte k counted from the address word").

## What has no text yet

A data-element or local whose type has a part below gets the old text (its size only) or no
line at all; nothing is guessed:

- arrays of more than two dimensions: the front end keeps the bounds of two (`fe_sym.bound_lo[2]`);
- a pointer to an array or to BYTES: three words (`data-patterns.md` section 5), what they hold
  was not measured; shown by its size;
- a BOOLEAN ARRAY PACKED parameter: what its descriptor holds was not measured; no line;
- BYTES ARRAY parameters (two dimensions): our ND-100 compiler refuses that routine heading
  ("not compiled yet: a routine with this kind of heading", `src/fe/lower.c`), and no real
  probe shows that descriptor on the ND-100.

A component of a RECORD PACKED is shown without its sign: `bits` is the bits as they are.

## Checked

`tests/nd100debug/planc_dap_views_test.js` (ctest `planc_dap_views_*_100`) stops each probe on a line
and compares every value shown with the source and the real program's print, and every array
element with `readMemory`: DA3, BE14, DR3 (one dimension, records, descriptors), DM1 (two
dimensions in the module, an array of pointers), LV3 (two dimensions and BYTES inside a routine),
DA10 (BYTES of two dimensions with the unused byte), PKN7 (rows of bits), DRD10 (BYTES with an odd
lowest index in a record), DBV1 and DBV2 (variants, pointers in the module and in a routine,
`at ^1`, NIL).
