# The order of the orders in an object - what an nd500-as object must say (BUGS.md N18)

Written 2026-10-12. Everything here was measured: real objects of PLANC-500 G decoded group
by group in order, real domains of ND Linker B01 compared byte by byte with the domain our
whole chain made (`planc`, `nd500-as -L`, `ndlink`). The real files are in
`tests/ndlink/order` (`LIST` there says what each link is).

## 1. In short

- For a program of ONE module (and for several modules in one file where the exporting
  module comes first) our chain already made the real domain file, every byte: 159 of the
  159 probes of `tests/bytes/MATCH` that had a real domain.
- It did not as soon as a name was **referred to before it was defined**, or two
  definitions of one file had to come in the real order. Three things in the link
  information then differed, and nothing else in the file.
- The cause was not in the linker's table (it is B01's table, `linkinfo.c`) but in what
  reached it: an nd500-as object does not hold the order in which the compiler wrote
  things, does not say which kind of symbol an outside name is, and has no trace of a
  reference to a name the object itself defines.
- The fix has two halves. The compiler says the three things in the assembly text, with
  names the assembler passes through unchanged (section 4). `ndl_load_aout` reads them and
  carries out definitions and references in the order the real object has them (section 5).

## 2. The facts: which bytes differed

Our domain against the real one, before the fix. "05B" is the byte after the name length of
a link information entry; its bit 10H is left over from a reference that had the block
before (`link-information-format.md` section 3).

| Link | Differing bytes | What they are |
|---|---|---|
| LK01 (one file; the importing module first) | 5, all link information | 05B of LKARR, LKDAT (06H for 16H) and LKSUM, LKFWD, LKPUT (02H for 12H): the five names the real object refers to before it defines them |
| LK02 then LK03 (two files that import from each other) | 140, all link information | the list is right; the 243 bytes behind it are other entries of the table (ours 248): the entries lay at other places in the table |
| LK03 then LK02 | 8, all link information | MDAT and MPUT, same chain, same value 08000004H, stand the other way round: of two such entries the one made LATER comes first, and the real object defines MDAT first |
| chat server (CHATSV, CHATLIB, three libraries) | 188 link information, 2 program | 05B of seven entries (XRADDROF, HSYEAR, HSHOUR, HSDAY, HSMIN, CMENCTO: 02H for 12H; TRENC: 12H for 02H) and the bytes behind the list. The 2 program bytes are one instruction of XRADDROF in CHATLIB (64A2H, 64A6H): the compiler's, not the linker's |

Fed the REAL objects, `ndlink` wrote the real file in all of these.

## 3. The root: what the real object says and an nd500-as object does not

`LK01.NRF`, every group that names a symbol, in order (P and D: the area, then the offset):

```
module 1   MSA            P 4
           REF LKPUT      P 17      not defined yet: a table entry
           DRF LKDAT      P 1F      not defined yet
           REF #UTI4      P 3D
           DRF LKARR      P 45
           REF LKSUM      P 53
           REF #UTI4      P 6F
module 2   DDF LKDAT      D 4DC     takes its waiting entry out, gets that block: 16H
           DDF LKARR      D 4E0
           DEF LKPUT      P 7B
           DRF LKDAT      P 84      its OWN exported data-element, by name; defined: no entry
           REF LKFWD      P 8E      its own routine, declared ahead with "?": an entry
           DDF LKMID      D 4F0     a data-element declared between two routines
           DEF LKSUM      P 95
           DRF LKMID      P A7
           DEF LKFWD      P AC
           DRF LKMID      P B5
```

The rules PLANC-500 G follows, read from this object, from LK02 to LK05 and from the chat
server (715 such groups):

1. **Every use of a name that is exported or imported is a REF (routine) or DRF
   (data-element) group by name** - wherever the name is defined: another file, a later
   module of the same file, later in the same module, or earlier. (A name that is neither
   is an APA or ADA group, an address.)
2. **A module is one stream.** The data-elements in front of the first routine (DMO, DDF
   ..., PMO); then each routine as it comes: DEF if it is exported, its code with the REF
   and DRF groups in address order; behind the routine the literals and descriptors of that
   routine (DMO ... PMO; a descriptor of an imported BYTES is a DRF in the data area,
   `LK04.NRF`: three of them) and the data-elements declared before the next routine.

What our object had of that, read with `nd500-dump -s -r`:

| The real object says | The nd500-as object |
|---|---|
| the order of all groups | text and data are two parts with a relocation table each; the symbols come in the order of the assembler's hash table (CHATLIB: TRID, CMENCTO, XRADDROF, CMENC, KSAY ...); the text relocations are not even in address order (BE43: 55H before 4DH) |
| REF or DRF: which kind of symbol | an undefined symbol has no kind |
| a reference by name to a name the file defines | the assembler fills it and writes "an address in the text / in the data" |

`ndl_load_aout` defined all global symbols first, in table order, and then went through the
relocations. So no name was ever referred to before it was defined inside one object, the
definitions came in hash order, and a reference had no kind (`REF_ANY`).

## 4. What the compiler writes (the contract with `src/planc/be-nd500/emit.c`)

Three things, all names in the assembly text; `nd500-as` is not changed.

| In the text | Meaning | Where in `emit.c` |
|---|---|---|
| `nddrf_NAME` as the operand, in place of the data-element's label | a use of the exported or imported data-element NAME (its link name): a DRF | `var_name` |
| `ndref_NAME` | a use of the exported or imported routine NAME: a REF | `routine_name` |
| `planc_syncN_d:` in the data and `planc_syncN_t:` in the text, N = 0, 1, 2 ... through the file | "when the text was written up to `_t`, the data was written up to `_d`": behind the data-elements in front of the first routine of a module, and behind every routine (its literals and the data-elements declared after it) | `emit_unit` |

The definitions stay as they were (`.globl NAME`, `NAME:`). No object defines a name that
starts with `nddrf_` or `ndref_`, so the assembler leaves every such reference to the
linker by name. The marks are local labels; they stay in the object and the linker drops
them, like `planc_text_end` and `planc_data_end`.

## 5. What `ndlink` does with it (`src/ndtools/ndlink/link.c`)

- `aout_reference_name`: `ndref_X` is a reference to the program symbol X, `nddrf_X` to the
  data symbol X; what is left is read like any name (`ndlib_Y` is `#Y`). A plain outside
  name says no kind and is treated as before (section 7).
- `ndl_load_aout` lists the global definitions and all relocations of the object, gives
  each its place in the stream and carries them out in that order:

  ```
  text up to mark 0, data up to mark 0, text up to mark 1, data up to mark 1, ...
  ```

  inside a piece by rising address, a definition before a reference at the same address;
  data behind the last mark after all text. A definition is `define_symbol` and a reference
  `refer_to` - the same two routines the DEF, DDF, REF and DRF groups of an NRF module go
  through, so the table gets the same orders in the same order.
- An object without marks is loaded as before (table order).

## 6. The proof

- `ndlink_oracle`, case "the links of tests/ndlink/order": the 19 links of
  `tests/ndlink/order/LIST` with the REAL objects - the whole file is B01's.
- `domains_nd500` (`tests/bytes/domains_nd500.c`): every probe of `tests/bytes/MATCH` and
  the links of `tests/bytes/DOMAINS` through OUR whole chain, the whole domain file
  compared with the real one, with an open list that names a `BUGS.md` cause per domain.
  After the fix: LK01, LK02+LK03, LK03+LK02, LK04+LK05, LK05+LK04, and LK02, LK03, LK05
  alone are the real file; the chat server has the real link information and is open for
  the two program bytes of section 2.

## 7. What is left

- **A plain outside name** (an object written by hand or by another compiler; the run-time
  routines `ndlib_X` our compiler calls) says no kind: entered as a reference to a program
  symbol, taken out by either definition. For such an object the link information is the
  real one only when no data symbol is referred to before it is defined.
- **An object without marks** is loaded in table order.
- **Module boundaries** inside one object are not said. Nothing in the table depends on
  them for PLANC: at END the real linker takes out names that start with the byte 1EH, and
  PLANC-500 G makes none.
- **The stack array of INISTACK** is written by `emit.c` with its own label; if it were
  exported the real compiler would write a DRF. Not measured.
