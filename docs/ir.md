# The IR - the contract between the front end and every back end

This is the one data structure every part of the compiler agrees on. The front end produces it,
the linter and LSP stop just before it, and every back end (C, ND-500 assembly, ND-100 assembly,
later LLVM) consumes it. Nothing in the front end knows a target beyond the *layout facts* in
section 2; nothing in a back end sees an AST.

Rules for changing this file: a new PLANC construct that needs an operation is added here first,
with the manual citation, before any back end implements it. Citations are to
`ND-60.117.5 EN PLANC Reference Manual.md` (RM), `ND-860117-6-EN PLANC - User Guide and
Reference Manual.md` (UG), `ND-20034-1-EN ND-Specific Programming & Advanced PLANC.md` (AP),
`ND-05.009.4 EN ND-500 Reference Manual.md` (CPU) and `docs/measurements/`.

## 0. What `src/planc/ir/ir.h` holds today (2026-10-11)

The sections below are the design. This section lists what is built; where the two differ,
`src/planc/ir/ir.h` is what the front end makes and the ND-500 back end reads, and its comments carry
the citations. Not built yet: REAL, sets, array pointers, the textual form of section 9.

- **Unit:** one `ir_unit` per module; the modules of one source file are chained through `next`.
  It holds the module's data-elements (`ir_var`, with `exported` / `external` for EXPORT and
  IMPORT), its string literals and its routines (`ir_routine`, also `exported` / `external`).
- **Routine:** a list of statements. `frame_size`, `in_slot`, `in_size`, `out_size` give the
  frame as the front end laid it out (parameters, value slot, locals); the back end adds its
  temporaries after it. A routine declared inside another one has `outer` set and no code of its
  own: it is a local subroutine in the outer routine's list.
- **Expressions** are trees with a size of 1, 2 or 4 bytes. Mixed sizes are made explicit by the
  front end with `IRX_WIDEN`; `nonneg` marks narrow values that are never negative, `no_sign`
  compares and divisions that are done without sign and shifts that are logical. Which
  divide and which shift a source line gets is decided by the front end alone, from what the
  real compiler was measured to do (`docs/measurements/backend-2026-10-11.md` 1.23, 1.24); the
  count of `IRX_SHIFT` stays in its own size, only its low byte is read.
  - places: `IRX_VAR`, `IRX_LOCAL`, `IRX_ELEM` (array element, index folded to one), `IRX_AT`
    (storage reached through an address: `IND`, pointer `.` component), `IRX_DESC` (an array
    parameter's descriptor)
  - an **equivalence** of the module (`TYPE : name = other`, RM 4541) has no `ir_var` of its
    own. A use of `name` is an `IRX_VAR` of `other`'s entry, with `name`'s own size, REAL mark
    and bounds, and the mark `equiv` = n (the n-th equivalence of the module; 0 for a use by
    the data-element's own name). Chosen over an entry of its own that lies on the other one,
    because then every back end would have to skip such entries when it lays out, names and
    describes data. Only the ND-100 back end reads the mark: PLANC-100 F keeps one word with
    the address of a data-element per name (tests/oracle100 EQR1 to EQR3, DA3D); the ND-500
    and C back ends ignore it, so their output does not change.
  - values: `IRX_CONST`, `IRX_WIDEN`, `IRX_NEG`, `IRX_ABS`, `IRX_INV`, `IRX_BNOT`, `IRX_ADD`,
    `IRX_SUB`, `IRX_MUL`, `IRX_DIV`, `IRX_MOD`, `IRX_POW`, `IRX_SHIFT`, `IRX_AND`, `IRX_OR`,
    `IRX_XOR`, `IRX_REL`, `IRX_STORE`, `IRX_CHANGE`, `IRX_INCR`, `IRX_DECR`, `IRX_CALL`,
    `IRX_ADDR`, `IRX_NEW`, `IRX_TEXT_MOVE`
  - arguments only: `IRX_ADDR_STR`, `IRX_ADDR_ARR` (an array passed as its descriptor)
- **Calls** have two exits (section 6): `handler` names the ON ROUTINEERROR handler in force,
  `leave_slot` the return slot of the routine-inside-a-routine the call stands in. Arguments
  carry a mode: value, WRITE, READ WRITE, descriptor.
- **Statements:** `IRS_EVAL`, `IRS_OUTPUT_INT` / `_BOOL` / `_TEXT`, `IRS_LABEL`, `IRS_JUMP`,
  `IRS_JUMP_IF`, `IRS_JUMP_UNLESS`, `IRS_LOOP_UP`, `IRS_LOOP_DOWN`, `IRS_RETURN`,
  `IRS_ERRETURN`, `IRS_FATAL`, `IRS_INLINE_RETURN` (section 4), and the local subroutine: `IRS_SUB_ENTRY`, `IRS_SUB_CALL`,
  `IRS_SUB_RETURN`, `IRS_SUB_END` - used for the body of a FOR over a list, a routine inside a
  routine, and a handler.
- **Control structures** (IF, DO, WHILE, FOR, CASE, GO) are lowered to labels and jumps by the
  front end. CASE is a chain of compares, not a jump table.

## 1. Shape

A **unit** is one compilation (one source file). It holds, in order:

```
unit
  target_facts            section 2 - what was assumed about the target when laying out data
  constants               compile-time constants ($CONSTANT and CONSTANT), kept for listings
  types                   every named and anonymous type, laid out (size, alignment, fields)
  modules[]               nested as in the source; only the innermost ones hold code (RM 9647)
    exports[]  imports[]  name, alias, type, SYSTEM/COMMON flags (RM 8.3, 8.4)
    globals[]             static data with optional initial value images (a REAL in an image is
                          the ND-500's float bits; `real_at` lists where each REAL lies, so that
                          a back end with IEEE REAL can turn them into its own numbers)
    routines[]            section 4
    main                  the PROGRAM, if any; marks the main start address (NRF MSA)
```

The IR is a **tree of basic blocks inside routines**, not SSA. Values live in named *slots*
(locals, temporaries, parameters, globals) with a type; operations read and write slots. This
matches both targets that matter first: the ND-500 is a memory-to-memory machine whose code
generator wants addressable operands, and C is happy with named variables. An SSA form can be
derived later for an LLVM back end; nothing here prevents it.

Every IR node carries the **source position** (file, line, column) it came from. Listings, the
`$OBLIST` comparison and the debugger all key on it.

## 2. Target layout facts

The front end lays out data, because PLANC exposes layout to the program (`SIZE`, `BIT_SIZE`,
`BIT_POSITION`, `FORCE`, PACKED records, `$TARGET-MACHINE`). It does so from one small record
the driver fills in per target. Nothing else about the target reaches the front end.

| fact | ND-500/5000 | ND-100 | MC68000 (F and later) | host (64-bit) | source |
|---|---|---|---|---|---|
| `word_bytes` | 4 | 2 | 4 | 4 | RM 11614-11619 |
| `addr_unit_bytes` | 1 | 2 (word addressed) | 1 | 1 | RM 11719 |
| `INTEGER` bytes | 4 | 2 | 4 | 4 | UG 5717-5733 |
| `BOOLEAN`/`ENUMERATION` bytes | 4 (2 with `$OPTION BOOLEAN2-ENUMERATION2`) | 2 | 4 (2 with option) | 4 | RM 11227, 11725-11733 |
| `REAL` bytes / `REAL8` bytes | 4 / 8 | 4 or 6 (32- or 48-bit hardware) / 8 | 4 / 8 | 4 / 8 | RM 11911-11963 |
| pointer bytes | 4 | 2 | 4 | 8 | UG 5732 |
| array pointer (descriptor) bytes | 12 per dimension | - (to verify) | - (to verify) | 3 x pointer size per dimension | UG 5731, 6202 |
| packed-record fill order | bit 31 down to 0, new word at next **byte** | bit 15 down to 0, new word at next **word** | as ND-100 | as ND-500 | UG 5655-5673 |
| alignment table | UG 5735-5745 / AP 2556-2573 | RM App. C | RM App. C | natural | |
| `$TARGET-MACHINE` value | 500 | 100 | 68000 | **to decide** - a new number, never 500 | RM 11186 |
| byte order | big | big | big | host | |

Host: integer sizes are the ND-500's on purpose, so a program compiled for Linux computes the same
values as on the ND-500. Only pointers differ. Programs that `FORCE` a pointer into an INTEGER
will not work on a 64-bit host; the front end warns when it sees that.

## 3. Types

```
I(n, signed)      n in {8,16,32}; BYTE = I(8,unsigned); INTEGER1/2/4 = I(8/16/32,signed);
                  INTEGER RANGE(l:u) = smallest I that holds l..u (UG 5727), plus the range for
                  checked mode
R(32) R(64)       REAL, REAL8 (REAL PRECISION(p) picks one, RM 4386)
BOOL(n)           n from target_facts
ENUM(n, names[])  value = position, first is 0 (RM 11733)
PTR(T)            plain pointer; T may be a routine type
ARRAYPTR(T, dims) descriptor: for each dimension (virtual origo, lower, upper), UG 6202
ARRAY(T, dims[]) packed?   fixed bounds; element layout per target facts; BYTES = ARRAY(BYTE) packed,
                  BITS = ARRAY(BOOL) packed bit-by-bit (UG 5649, 5820)
SET(base)         (members+7)/8 bytes (UG 5733); base is ENUM or INTEGER RANGE; max 255 members (UG 5824)
RECORD(fields[], base?, packed?)   fields have byte offset + bit offset + bit width; base = variant
                  parent (RM 14229-14237); routines in records are fields of ROUTINE type
ROUTINE(in, out, params[], modifiers)   see section 4
LABEL             target of GO
VOID
```

Access modes `READ`/`WRITE` are properties of a *declaration*, not of the type; the front end
enforces them and the IR only records which locals are READ-only statics (RM 9659).

## 4. Routines

```
routine
  name, alias, exported?
  modifiers      STANDARD | SPECIAL | INLINE | REFERENCE | NATIVE | MAINSTART  (AP 2600-2700)
  in_type, out_type
  params[]       name, type, access (READ | WRITE | READ WRITE)
  statics[]      READ-only locals: static storage, may be initialised (RM 9659, 9679)
  locals[]       stack-allocated slots, released on return (RM 9691)
  frame          per-target: size, alignment, where ERRCODE and parameters sit (section 8)
  nested[]       routines declared inside: they address the enclosing routine's frame directly
                 (UG 5687-5691), so each nested routine carries `outer` and its slots can name
                 `outer.slot`
  blocks[]       basic blocks; the first is the entry
  inistack?      the routine (or PROGRAM) performs INISTACK on a named global array (RM 9681-9691)
```

**Words of the frame the front end makes by itself** (`ir_hidden` in `src/planc/ir/ir.h`, the list
`hidden` of a routine; written by `note_hidden` in `src/planc/fe/lower.c`). The front end gives
room in the frame to some things the source does not declare: the limit of a FOR that is
worked out, the selector of a CASE that is worked out, the return address of an
ON ... ENDON handler and of the body of a FOR over a list of values. Each has a place like
any local and `frame_size` covers it, so a back end that reads nothing of the list has a
complete and correct frame - the ND-100 and the host back end do exactly that. The list
only says which words are of this kind: per word its kind, its offset, its size (1, 2 or
4 bytes), the first statement that uses it (`at`), and how far the frame reached just
before it was made (`before`: the offset, or less when bytes were left free in front of
the word to bring it to its alignment). The ND-500 back end reads it, because PLANC-500 G
has no such frame: it takes these words from the same pool as the part results that wait
over a call, at the statement that needs them, each in its true size at the frame counter
(`docs/be-nd500/byte-differences.md` sections 12.1 and 13.1; `frame_plan`, `hidden_take`
and `temp_new` in `src/planc/be-nd500/emit.c`). NOT in the list today: the words the set
operators, NEW of an array and a routine inside a routine make - those stay where the
front end put them on every target.

**Records, for the ND-500 layout** (round nine of the ND-500 back end; the comments at
`ir_expr.shape` and `ir_expr.rec_addr` in `src/planc/ir/ir.h` are the contract;
`docs/be-nd500/byte-differences.md` section 15 has what PLANC-500 G does). Three things
the front end says for `data_layout` 500 (the ND-500 and the host) and not for 100:
- **a record inside a record**, "outer . inner . x", is "the component x of the record at
  ADDR(outer . inner)": `IRX_AT` whose address is `IRX_ADDR` of the inner record's place,
  one such step per level (`record_through` in `src/planc/fe/lower.c`). The storage is the one
  the added-up offsets name; a back end needs nothing new for it (`IRX_AT` over
  `IRX_ADDR` of a place was always allowed). PLANC-500 G reaches it that way: R := the
  address with `BY RLADDR`, then `R.offset`;
- **an element of an array inside a record that is reached through an address** is said
  twice: the address arithmetic in `a`, as before, and in `c` an `IRX_ELEM` whose array
  is the component (`shape` 3 on the `IRX_AT`). A reader takes one of the two; the host
  back end takes `a`;
- **`rec_addr`** marks a 4-byte value that is the address of a record the source named
  as a record (a record as a parameter, in-value or out-value, "ADDR record"). It changes
  no value; the ND-500 back end loads such an address where it is needed and with a
  byte instruction.
The ND-100 text of every probe is the same with and without these (852 sources on one
snapshot of the tree, section 15.8 there).

**A record inside a record, for the ND-100 layout** (2026-12-12): "o . i . x" stays one
`IRX_VAR` of o whose `value` is the whole offset of x in o, as before, so every reader that
takes `value` reads the right storage. Two fields add what PLANC-100 F needs: `rec_nested` 1
and `rec_inner`, the byte offset of the record i in o. PLANC-100 F adds the word of each record
on its own: a REAL8 o.i.x with i at word 1 and x at word 1 of i is `LDA (o) ; AAA 1 ; AAA 1`,
not `AAA 2` (tests/oracle100 R8N4H lines 16 and 17, INPUT and OUTPUT). The front end sets
them for `data_layout` 100 only (`field_place` in `src/planc/fe/lower.c`; measured: two levels, a
record of the module, both words above 0, a REAL8 component - the rest is refused by name);
only the ND-100 back end reads them (`r8_is_comp2` in `src/planc/be-nd100/emit100_real8.inc`). The
ND-500 and C back ends ignore them and their output does not change.

**A component of a record reached through an address, for the ND-100 layout** (2026-12-13):
"q . x", q a record parameter (or a record reached through a pointer), stays one `IRX_AT` over
the word of the address with `value` the offset of x, as before. At word 0 that is the very
form a whole REAL8 WRITE parameter has (`IRX_AT`, value 0, over the parameter word), but
PLANC-100 F makes other code for the two: behind a literal stored into q.x it keeps X as the
address of q, so "q.x =: c" starts `COPY SX DA` (tests/oracle100 R8N4R line 12), and behind a
literal stored into a whole parameter x it does not, "x =: e" starts `LDA ,B x` (R8N4W line 8).
One field tells them apart: `rec_comp` 1 on the `IRX_AT` of a component. The front end sets it
in `field_place` (`src/planc/fe/lower.c`) for `data_layout` 100 only; only the ND-100 back end
reads it (`r8_is_refcomp0` in `src/planc/be-nd100/emit100_real8.inc`). The ND-500 and C back
ends never see it set.

**FOR, for the ND-500 layout** (round ten; `lower_for_range` in `src/planc/fe/lower.c` has the
rule and the probes, `docs/be-nd500/byte-differences.md` section 16.2). `IRS_LOOP_UP` /
`IRS_LOOP_DOWN` are made only for a control variable with sign whose limit is a
constant, a data-element of its own size or a word that was worked out. For a variable
of an enumeration, one of one or two bytes that is never negative, and a limit that is a
data-element of another size, the end of a round is ordinary statements: `IRX_INCR` or a
store of "variable + 1", then `IRS_JUMP_IF` on a relation. One new mark, `shape` 4 on
`IRX_STORE`: the value of that store is its source as it is, four bytes, not the part
that was stored (the relation is made with it). A limit that is a data-element is read
at every round by these forms only when the statements of the loop plainly cannot change
it (`for_keeps`); the manual has the limit worked out once (RM 7146, 7148; `BUGS.md`
C15). For the ND-100 layout the lowering is as before.

**A RETURN before the end of an INLINE body, for the ND-500 layout** (2026-12-22, BUGS.md B40;
`lower_inline_early_return` in `src/planc/fe/lower.c` has the rule and the probes). An INLINE
body is expanded in place; the RETURN that ends it is the value of the invocation with
`inline_go` set (worked out into W1, then GO 2B). A RETURN anywhere else in the body is the
statement `IRS_INLINE_RETURN`: `e` the value (NULL in a body without out-value), `label` the
label at the end of the inline code. The back end works `e` out into W1 and jumps to the
label. That label is not an `IRS_LABEL` when the routine has an out-value: it stands inside
the expression that uses the value, as `inline_end` (1 + the label) on the `inline_go`
expression, and the back end defines it right behind the GO 2B. W1 holds the value at the
label on every way into it, and the statement goes on from there. In a body without
out-value the label is an ordinary `IRS_LABEL` behind the body. PLANC-500 G, tests/oracle/be
IL14, IL16 to IL20: `W1 := 11B; GO 6B; W1 + 1B; GO 2B; W1 =: B.34B`. Only the ND-500 back end
writes it; the module has `ir_unit.inline_return` set and the host back end refuses it by
name; the ND-100 layout never gets it (the front end refuses it there: PLANC-100 F not
measured).

**Parameter passing** (UG 6194-6205, RM 7953-7983): scalars by value; `WRITE` scalars by address
(the callee stores through it on return); ARRAYs as a descriptor (origo, lower, upper per
dimension); RECORDs by pointer; the in-value (`@`) is a value in the routine's own slot. A
routine with a `STANDARD` modifier uses the target's foreign-language convention (ND-500:
`CALL`/`CALLG` with an explicit argument count, UG 5683, 5697; ND-100: T = count, A = list,
RM 12214); `SPECIAL` has no prologue or epilogue at all - the body is inline assembly and the
IR just carries it through (AP 2671-2680); `INLINE` is expanded at the call site by the front end,
so the IR never sees a call to it; `REFERENCE` is a routine reachable through a routine pointer
(to verify what the compiler does differently - check `$OBLIST` of AP 2645 against a plain one).

## 5. Operations

Every operation names a destination slot (or none) and operand slots/constants. Widths are
explicit; nothing is implicit about size.

**Data movement** `move dst, src` `load dst, [addr]` `store [addr], src` `addr dst, slot`
`field dst, rec, field` (bit-exact for packed) `index dst, arrayptr, idx..., checked?`
`descr dst, array` (make a descriptor) `conv dst, src, kind` (CONVERT: numeric; FORCE: bit copy,
sizes must match, RM 5.5) `select dst, enum/int, ...`

**Arithmetic on I and R** `add sub mul div neg abs mod pow shift inc dec` each with the result
type and a `checked` flag (section 7). Integer `/` discards the remainder; `MOD` takes the sign
of the dividend (`-27 MOD 5 = -2`, RM 5.2); `SHIFT` by a negative count shifts right with sign
extension for signed operands (RM 5.2). `**` has an integer exponent only.

**Logical / bitwise / set** `and or xor not` on BOOL, on I (bitwise) and on SET (intersection,
union, symmetric difference, complement); `in` (member of set, of a range, or of a list); set
`insert remove`; `card` (ABS of a set). BOOL `and`/`or` **may** short-circuit (RM 5.3 p.147) -
the IR says `and_sc`/`or_sc` so a back end is free to, and the front end never relies on the
right side being evaluated.

**Comparison** `cmp dst, a, b, op` with op in `= >< > < >= <=` on I, R, ENUM, PTR, BYTES
(lexical), SET (subset relations, RM 5.4 p.149), RECORD (= and >< only).

**Store operators** are not operations: `a =: b` is `move b, a` and the expression's value is
`a` (RM 5.1); `a :=: b` is a `move` with the expression value being the **previous** `b`
(RM 5.1 p.140), so the front end emits a temp. Both bind left at priority 1 and right at 12.

**Control** `br label` `brif cond, then, else` `switch value, cases..., else` (CASE/INCASE with
member lists and ranges) `label` and `go` (PLANC `GO label`, labels are declared data-elements of
type LABEL). Loops are lowered by the front end to blocks: `FOR x IN set DO ... WHILE c ...
EXITFOR ... EXITWHILE ... ENDFOR` becomes an induction over the set's members with two exit
blocks, so the IR has no loop node. The iteration order over a SET is ascending member value
(to verify against `$OBLIST`).

**Calls and exits** - see section 6.

**Runtime services** are ordinary calls to names the runtime defines; the IR carries them as
`call` with a `runtime` flag so a back end can inline or map them: `NEW`, `NEW ... IN`,
`DISPOSE`, `INISTACK`, `INPUT`/`OUTPUT` with a format string (RM 9.2-9.3), `OPEN`/`CLOSE`/
`BLOCKSIZE`/`FILESIZE` (RM 9.4-9.7), `APPEND`/`INSERT`/`REMOVE` on linked lists (RM 7.10),
`ASSERT` (raises ASSERTFALSE, default handler `#FATA`/`5FATA`, RM 7612-7618), `MONITOR_CALL`
(RM 8958). `MONITOR_CALL` is a target operation on the ND machines and a runtime call on the host.

**Inline assembly** `asm text, target` - the `$*` lines (RM App. A 0.19), kept verbatim with the
`$TARGET-MACHINE` value they were guarded by. A back end for another target rejects the unit if
it meets an `asm` not for it. A PLANC-500 G line (format 500) names its data-elements `%1` to `%9` in
the text: `%1` to `%4` are `e`, `e2`, `e3`, `e4`, `%5` on are `more[0]` on (`nmore` of
them, up to `%40`; `src/planc/ir/ir.h`, `IR_ASM_MORE`). Only POLY has more than four: two to forty operands,
every one may be a data-element, are taken by the real compiler (probes `tests/oracle/pre/ASP109`,
`ASP117`, `ASP122`).

## 6. Two-exit calls and handlers - how PLANC errors are modelled

PLANC has no unwinding exceptions. It has (RM 6.8, UG `ERRETURN`/`ON`, `docs/measurements/`):

1. **Every routine has two exits.** `RETURN`/`ENDROUTINE` take the normal one; `expr ERRETURN`
   takes the error one and leaves `expr` in the caller's `ERRCODE` slot (RM 12243, 12348, 12390).
2. **A call therefore has two successors.** `call dst, routine, args..., ok: L1, err: L2`. The
   front end decides `L2` **at compile time by text order**: the nearest `ON ROUTINEERROR` block
   that textually precedes the call in the same routine (RM 7549), else the routine's own error
   exit (RM 7585, UG 8037: the error is "simulated" one level up).
3. **Handler blocks are local subroutines**, not jump targets: `ON ... DO stmts ENDON` runs and
   then **returns to just after the statement that raised the condition** (RM 7579, UG 9405),
   unless it leaves by `GO`, `RETURN` or `ERRETURN`. In the IR a handler is `handler H { blocks }`
   with a `resume` terminator; a call whose error edge targets `H` is written
   `call ..., err: handler H` and the back end implements "run H, then continue at the next
   statement of the *call site*". On the ND-500 the real compiler does exactly this: the handler
   body is an `ENTD` nested routine that returns through its saved link (measured, TRAP2.DOM).
4. **Which conditions can reach a handler** (RM 7559-7577, UG 9397-9419): `ROUTINEERROR` (from
   `ERRETURN`), `ASSERTFALSE` (from `ASSERT`), `OVERFLOW`/`POINTERERROR` only when the
   hardware trap is enabled and only in the raising routine; `RANGEERROR`, `STACKERROR` are
   "not implemented" by ND - the front end warns, as the real compiler does for `RANGEERROR`.

What each target does with this is a back-end concern (section 8), and none of them need
`setjmp`, signals or a stack unwinder.

## 7. Checked arithmetic - measured, not assumed

`docs/measurements/nd500-traps-2026-10-11.md`: a default-linked PLANC-500 program has **no**
traps enabled. Integers wrap to their width; `x / 0` yields the largest value with the sign of
`x`, and `0 / 0 = 0` (CPU 6.5 "Divide by Zero"); `ON OVERFLOW` is never entered.

Therefore:

- Every `add sub mul neg div mod shift inc dec` on I has `checked = false` by default and
  **the semantics above are mandatory on every target**. The C back end must implement wrap with
  unsigned arithmetic (signed overflow is undefined in C) and must guard every divide to
  produce the ND result (x86 traps on `/0`, ARM returns 0). This is not optional.
- `checked = true` is set by a compiler option (name to decide; it is the equivalent of the
  linker's `SET-TRAP-CONDITION OWN ENABLE ... OVERFLOW DIVIDE-BY-ZERO`). A checked op that
  overflows or divides by zero raises the PLANC condition: `ERRCODE := 7611B` (OVERFLOW) or
  `7614B` (DIVIDE-BY-ZERO) and control goes to the nearest preceding `ON OVERFLOW` handler, else
  the routine's error exit - the same numbers the ND exception library uses (ND Linker manual
  6.7, table at 2854-2861), so a program written for `utDefineTraps` + `ON ROUTINEERROR`
  reads the same codes.
- `index ..., checked` follows `$OPTION ARRAY-INDEX-CHECK` (RM 11223) and raises
  `7632B` (ILLEGAL-INDEX, bit 26) the same way.
- Unsigned operands never raise OVERFLOW (RM App. G restriction 6).

Still to measure on the real machine before the host runtime is written: what real SINTRAN does
when a trap *is* enabled and reported to the monitor (the nd100x + ND-5000 lane), and the ND-500
`REAL` rounding and `OUTPUT` formatting of reals.

## 8. What a back end must supply

| | ND-500 | ND-100 | host C |
|---|---|---|---|
| frame | B-relative: PREVB 0, RETA 4, FREES 10B, ERRCODE 14B, N 20B, params from 24B (RM 12329-12338); `ENTS`/`ENTM`/`INIT` prologue (UG 5685) | B-relative, fields at -200..-172 octal; `5INIT`/`5ENTR`, `5LEAV`/`5ERET` (RM 12199-12268) | C locals; a `struct frame` only where a nested routine or `NEW ... IN` needs addressable slots |
| call | `CALL`/`CALLG`; ordinary calls followed by `IF K RET` (UG 5685) | `JPL`, skip return (RM 12268) | `if (f(...)) goto err_edge;` |
| error exit | set K, value in I1 and caller's ERRCODE (AP 2581) | `5ERET` | return nonzero, ERRCODE in caller frame |
| out-value | I1 / A1 / D1; arrays and big sets from the leaving frame (UG 5700-5701) | A / AD / TAD (RM 12230-12241) | C return value, or out-parameter for aggregates |
| handler | `ENTD` nested routine, return via saved L (measured) | `JPL` to the group (RM 12268) | local block + per-site resume index |
| checked ops | enable OTE bits + `ENTT` handler, or explicit `IF O`/`IF DZ` tests (to decide by `$OBLIST` comparison) | explicit tests | explicit tests, always |
| INISTACK / NEW | `INIT`/`ENTM`, stack in the named array | `5INIT` | runtime keeps a PLANC stack in the named array so `NEW ... IN stack` and multiple stacks (UG 6172-6182) behave |
| MONITOR_CALL | `CALL $F8000000+n` trampoline (nd500-dis annotates these) | `MON n` | `libplanc_mon(n, args...)` |

## 9. Textual form

For tests and for the `--emit-ir` switch the IR has a textual form, one node per line, S-expression
style, round-trippable (`parse(print(ir)) == ir`). The unit tests for the front end compare
emitted IR text against expected files; the unit tests for a back end start from IR text, so a
back end can be tested without the front end. Exact syntax is defined by the implementation's
printer and checked by the round-trip test; this document fixes only *what* is represented.

## 10. Open items (each is a measurement or a decision, not a guess)

Decided (owner 2026-12-11): `$TARGET-MACHINE` gives 500 on the host and in .snx, the value the driver
already uses; both lay out data as the ND-500 does, so a program takes its ND-500 path there.

- The option name for checked arithmetic.
- 48-bit ND-100 REAL (RM Table 1) - only matters for the ND-100 back end.

## 11. Corrections from measurements (2026-10-11)

The sections above were written before the real compiler's output was catalogued. Where they
differ from what was measured, the measurement holds and the code follows it:

- **Set size** (section 3): not `(members+7)/8` bytes. PLANC-500 G uses whole 4-byte words, one
  bit per member, on a multiple of 4 (`docs/be-nd500/code-patterns.md` 1.2; `src/planc/fe/layout.inc`).
- **Array pointer** (section 2): 12 bytes in all for a one-dimension array or BYTES - address for
  index 0, low bound, high bound (code-patterns 1.5).
- **ERRETURN** (sections 6 and 8): the failing routine does not store into the caller's ERRCODE.
  It leaves the value in W1 and returns with `RETK`; the handler in the caller stores W1 into
  `B.14B` (code-patterns 2.2, 6.7).
- **Records** (section 3): a record variable is not aligned in the data area; its components are
  aligned from the start of the record (code-patterns 1.2).

Measured on PLANC-500 G on 2026-12-11 (PLAN.md C12; these were open items of section 10):

- **Array parameter of two dimensions** (probe `tests/oracle/be/AQ01`, `INTEGER ARRAY ARRAY`
  parameter, argument `m(1:3,2:5)` of the module; prints `1 3 2 5 11 35 24`): six 4-byte words,
  in this order - the address the array would have for element (0,0), the lowest and the highest
  first index, the length of a row (the number of elements in the SECOND dimension, here 4), the
  lowest and the highest second index. The caller writes `W4 := address of m - 24; W4 =: R.24B;
  W SET1 R.30B; W MOVE 3B,R.34B; W MOVE 4B,R.40B; W MOVE 2B,R.44B; W MOVE 5B,R.50B`. In the routine
  an element `a(i,j)` is `W2 := B.40B; W2 * i; W2 + j; W3 := IND(B.24B)(W2)`, and MININDEX /
  MAXINDEX of the second dimension read `B.44B` / `B.50B`. The same six words as a `BYTES ARRAY`
  (probe RW03, BUGS.md PD1). Our compiler matches AQ01 byte for byte (`tests/bytes/MATCH`).
- **`REFERENCE`** (probe `tests/oracle/be/AQ02`, prints `6 8 10 13`): parameters go by address as
  for `STANDARD` (code-patterns 3.5) - the argument count and one address per parameter in the
  `CALL` (`CALL byref,1B,w`), a constant or an expression first stored in a frame temporary,
  inside `W1 := IND(B.24B)` - and the call is followed by `IF K RET` as an ordinary call is. More
  measured the same day (BUGS.md C22): an INTEGER ARRAY parameter is NOT one word as for STANDARD -
  the caller builds the three words of a descriptor in its own frame and passes three addresses
  (`CALL sum,3B,IND(B.24B),IND(B.30B),IND(B.34B)`, probe AQ05), and these words are never used
  again in that routine (AQ08); an in-value comes in W1 loaded just before the CALL and is stored
  in the value slot behind the parameters (AQ03); WRITE parameters are the address of the
  data-element (AQ06); ERRETURN is `RETK` as anywhere (AQ04); a REFERENCE routine inside a routine
  is compiled into a program that does not work (AQ07). In the IR a REFERENCE routine has
  `standard` and `reference` set, and an array argument is `IRA_DESC` (`src/planc/ir/ir.h`). Ours matches
  AQ02 to AQ06 and AQ08 byte for byte; the forms not measured are refused by name.
- **Order of `FOR x IN set`** (probe `tests/oracle/be/FS01`, prints `2 5 6 1 33 40 2 5 6`; FS02):
  the members are visited from the lowest to the highest - the control variable runs from 0 to the
  last literal of an enumeration, or to the last bit of the set's words for a set of numbers, and
  the body runs for each member that is in the set. `IN REVERSE` over a set gets the warning NOT
  IMPLEMENTED and runs forward (FS02; docs/real-compiler-faults.md). Ours does the same
  (`for_set_members` in `src/planc/fe/lower.c`, BUGS.md T9).
- **Shape of the form** (sections 1 and 5): statements hold expression TREES; values are not
  flattened into temporaries. `src/planc/ir/ir.h` is the definition; this document describes intent.
- **Not every construct is in the form yet.** `src/planc/ir/ir.h` lists what is covered; the front end
  refuses the rest with a diagnostic.
