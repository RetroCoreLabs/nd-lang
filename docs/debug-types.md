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
| `desc TYPE` | a parameter that is an array or BYTES: three words, the WORD address index 0 would have, the lowest and the highest index (`docs/be-nd100/data-patterns.md` 2.4) |
| `ptr TYPE(LO:HI)` | an array declared inside a routine: one frame word that holds the WORD address index 0 would have |
| `ref TYPE` | a record parameter: one word that holds the WORD address of the record |

Element k of an array lies at byte `2 * (address for index 0) + k * (bytes of an element)`;
byte 0 of a word is its high byte. For BYTES that is the rule of `data-patterns.md` 2.7 ("the
byte of index k is byte k counted from the address word").

## What has no text yet

A data-element or local whose type has a part below gets the old text (its size only) or no
line at all; nothing is guessed:

- arrays of more than one dimension;
- BOOLEAN ARRAY PACKED (bits per element);
- BYTES with an odd lowest index inside a record (where the unused byte lies was not checked);
- variant records (a record with a base record);
- pointers (`prec POINTER`): shown as a plain word, the address;
- BYTES arrays of two dimensions as parameters.

A component of a RECORD PACKED is shown without its sign: `bits` is the bits as they are.
