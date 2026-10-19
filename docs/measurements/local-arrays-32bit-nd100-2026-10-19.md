# Arrays of 32-bit elements in a routine, and of records: what PLANC-100 F writes

Measured 2026-10-19 on the real PLANC-100 F, BRF-LINKER and PLANC-1BANK (`tools/oracle/run-probes100.sh`;
object read with `LIST-BRF-CODE`). Probes `tests/oracle100/LX*.PLNC` with `.diag` and `.out`; real
objects and program files in `tests/nd100-golden`. Closes the 32-bit part of `BUGS.md` D13.

## 32-bit elements (built; all the real object word for word)

A routine array of `INTEGER4` is the same as an INTEGER array with two words per element:
- one frame word for the pointer, in the place of the declaration among the locals;
- the elements lie behind the words for waiting values, `2 * count` words;
- entry: `COPY SB DA ; AAA 0 ; (AAA delta ; STA ,B pointer)` per array; the address for index 0 is
  `2 * lowest` words in front of the first element (`ia(1:3)` then `q(1:3)`: `AAA -1`, then `AAA 2`);
- element: the index doubled in A (`LDA n ; SHA 1 ; COPY SA DX`), a constant index doubled at
  compile time (`SAX 2`), `LDD ,X I ,B ptr` / `STD ,X I ,B ptr` - the code the module array and
  an array parameter already had;
- two dimensions (LX6): `SAA 3 ; ADD ,B j ; SHA 1`, a constant pair folded (`m(2,3)` is `SAX 22`),
  origin `-(first * length + second) * 2` (`AAA -10`); the same at the module level (LXA);
- the order of arrays with several kinds in one routine is the hash order of `data-patterns.md`
  2.15 (LX2: `ia` before `q`; LX9 with BYTES and INTEGER).

| Probe | Shape |
|---|---|
| LX1 | `INTEGER4 ARRAY q(0:3)` in a routine, constant and variable index, load and store |
| LX2 | `ia(1:3)` and `q(1:3)`, FOR over the elements, a sum |
| LX6 | `INTEGER4 ARRAY ARRAY m(1:2,1:3)` in a routine |
| LX7 | `q(-2:2)` in the main program, an element beside an operator, `q(n - 1)` |
| LX8 | the local array handed to a routine with an `INTEGER4 ARRAY` parameter |
| LX9 | BYTES, INTEGER4 and INTEGER arrays together |
| LXA | `m(1:2,1:3)` and `q(0:3)` of the module, variable and constant indexes |
| LX4, LXD, LXE | a record in a routine (a plain one, handed on as a parameter) and the module twin: already the real object |

Code: `lower_local_array_100` (`src/fe/lower.c`, element size 4), `long_elem` (`emit100_long.inc`,
two dimensions through `elem_of`). Limit: 16383 elements.

## Not built (kept as probes, on no list)

- **LX3, LX5, arrays of records in a routine or the main program.** Real code: `ra(1:4)` of
  3-word records: entry `COPY SB DA ; AAA 0 ; AAA -3 ; STA ,B ptr` (origin `-lowest * words`);
  `ra(2).cb` is `LDX ,B ptr ; AAX 6 ; STA ,X 1`; a variable index is worked out in A with
  `MPY * 3` and added with `RADD`. Refused by name; the front end needs an element form.
- **LXC** (32-bit component of a local record): ours has an extra `LDD ,B` behind the `STD ,B`.
- **LX2P, LX2M** (`i * 70000 =: q(i)`): the slot for the product differs (module too).
  The three are in `BUGS.md` D13c.
