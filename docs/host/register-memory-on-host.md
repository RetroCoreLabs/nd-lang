# The real compiler's register memory in a host program (PLAN.md A3; owner answer Q21)

**Decision (owner, 2026-10-14, Q21):** a host program prints what the real ND-500 program prints, also
where that comes from the register memory of PLANC-500 G and not from the manual. This page says how the
C back end gets there without a second copy of the rules of `src/planc/be-nd500/regs.inc`.

## 1. What must be copied

Six probes, each the real object on the ND-500 (`bytes_nd500`) and printing the real output there
(`e2e_nd500`). The host prints the manual's value today. Sections of `docs/be-nd500/byte-differences.md`:

| probe | section | the shape | real ND-500 prints | host prints today | what the real code does |
|---|---|---|---|---|---|
| `BE08` (and `BE08A` to `R`) | 26 | `w =: u1; u1 =: w`, `u1` a RANGE (0:255) | 300 | 44 | the register stored into `u1` counts as `u1`, uncut |
| `RM07` (and `A` to `C`) | 30 | `0 =: d; ++ d; d =: e` | 19 | 20 | `d =: e` is `W STZ e`: "last stored with 0" still names `d` |
| `PT01` | 31 | `c + 1 =: a; 7 =: IND(p); a =: d` | 4 | 7 | a store through a pointer forgets nothing; `a` read from the old register |
| `PL01` | 31 | `q.f1 + q.f2` read through a register that held `q` before `ADDR r2 =: IND(qq)` | 4 and 4 | 4 and 6 | the same rule |
| `FL04` (and `FL05`) | 32 | a handler's part result and the part result of the statement it serves share a frame word | 14 | 24 | one pool of frame words; the handler overwrites the waiting value |
| `CS08` | 29 | ENDROUTINE behind a CASE without ELSE whose groups all RETURN | 1, then stops | 1 0 11 12 ... | no RET: `f(0)` runs on into the next routine |

The tutorial program `ch07/T0705` is the shape of `BE08` (`tests/tutorial/HOST-OPEN`).

## 2. Not chosen: a register memory of its own in the C back end

The C back end could model registers, stamps and the two entries "last stored with 0 / 1" itself. Every
rule of `regs.inc` (6 725 lines on 2026-10-14, built and measured in fifteen rounds) would then live twice, and a
rule changed on the ND-500 side would leave the host printing something else without any test saying
which side moved. Rejected.

## 3. Chosen: the ND-500 back end leaves facts, the C back end reads them

`planc --emit c` runs the ND-500 back end over the same `ir_unit` first (the driver hands both back ends
the same unit: `src/planc/driver/planc.c`). Its assembly text is thrown away. While it writes, it notes in a
side table, keyed by the address of the IR node (`const ir_expr *` or `const ir_stmt *`; the IR is not
changed), every place where the code it writes gives another value than the plain meaning of the IR:

| fact | written by the ND-500 back end where | the C back end does |
|---|---|---|
| `KEEP(node, n)` | a value goes into a register that a later read is served from (the source of a store, `val_store`) | keeps the value, uncut and 32 bits, in a C variable `k<n>` as it works the node out |
| `FROM(read, n)` | a read of a data-element is served from a register that holds the value of `KEEP` number `n` and not what the data-element holds now (the mark of section 26, a register kept over a pointer store, section 31) | reads `k<n>` instead of memory |
| `CONST(read, v)` | a plain copy of a data-element is written as `W STZ` / `W SET1` from the entries "last stored with 0 / 1" while the data-element holds something else (section 30) | takes the number `v` instead of memory |
| `WORD(node, offset)` | a part result that waits is put into the frame word `B.offset` (section 32) | keeps that part result in the program's memory at `B + offset` and reads it back from there, so the handler's own part result overwrites it as on the ND-500 |
| `FALL(routine)` | ENDROUTINE writes no RET (section 29) | see section 4: not designed until measured |

A fact is written only where the two values can differ: the back end knows it, since it is the place
where it leaves out a cut or a reload that the plain meaning would need. A program with none of the six
shapes gets no facts, and its C text stays as it is today, byte for byte (the 160 programs of
`e2e_host` are the proof).

**When the ND-500 back end refuses** a program, the host compile refuses it too, by name: the host must
print what the ND-500 program prints, and without the ND-500 code nobody knows what that is. The
programs of `e2e_nd500` and the tutorial programs that pass `tutorial_host` compile for the ND-500
(their gates), and the seven host probes of `tests/host/probes` were compiled for the ND-500 on
2026-10-14 without a message. So this loses nothing that passes now.

**The cost.** A host compile runs both back ends. A whole ND-500 compile of the chat server
(`tests/corpus/ndinsight/CHATSV.PLNC`, the largest source) took 0.16 seconds on 2026-10-14 (Debug build
with sanitizers); the host gate's time is the C compiler's.

## 4. CS08: what must be measured first

On the ND-500, `f(0)` with no RET runs on into the ENTS of the routine placed behind `f` in the object.
What that routine then sees as its parameters, which frame its ENTS builds on, and where its RET returns
to, were not read in a trace. Until a trace of `CS08` under nd500x shows it, `FALL` is not built: the
host compile of a routine that would get `FALL` is refused by name (`BUGS.md` H15 gets a line), rather
than given a guessed tail call.

## 5. Order of the work (PLAN.md A4 to A9)

1. DONE 2026-10-14: the side table (`src/planc/ir/ir_facts.h`), the driver step (`src/planc/driver/planc.c`),
   `KEEP` and `FROM` for the mark of section 26 (`regs.inc`: `fact_keep`, `fact_read`, the flags
   `diff` and `kept` of every register, merged at labels like `zext`; `emit_c.c`: `fact_read_c`,
   `fact_keep_c`, the copies `rg[4..7]`), and a third fact `STOP` that refuses a host compile
   where a read is served from a register whose value was not followed. `BE08` to `BE08R` are in
   `e2e_host` and print the real output; `T0705` passes `tutorial_host`; unit case
   `be_nd500.facts_for_the_host`. The C text of a program without the mark is unchanged: the
   160 programs that passed before still pass.
2. DONE 2026-10-14: `CONST` (`fact_const`; the two entries are marked `diff` by an operation in
   place, `write_note_in_place`): `RM07` to `RM07G` in `e2e_host` (A5).
3. DONE 2026-10-14: the pointer store marks every entry that names a data-element
   (`through_pointer_note`): `PT01` to `PT03`, `PL01` to `PL05` in `e2e_host` (A6, A7). A
   register named after a frame word (the in-value, a handler's error value, an own
   temporary) has no IR node the C side could copy; a read served from one after a pointer
   store is a STOP. None of the 195 programs of `e2e_host` reaches one.
4. DONE 2026-10-14: `WORD` (A8). Two changes against section 3: the word is not a place in
   the program's frame but `fw[offset / 4]` in the C function (the first try wrote into the
   frame at the real compiler's offsets, which lie inside the host's own frame - BE24 and BE29
   broke); and the value of a call whose handler ran is W1 as the handler left it, so the
   handler's return gets a FROM on the statement (`planc_w1 = rg[4]`), nothing when W1 still
   holds what a call left (`native_w1`, set in `call_done`), or a STOP that becomes a
   `planc_stop` at run time - only a program whose handler runs stops. For that W1 is followed
   through every part result (a KEEP in `eval` for a value in a register). `FL01` to `FL05` in
   `e2e_host` (200 of 200).
5. DONE 2026-10-14 (A9): the trace of `CS08` under nd500x shows the value with no group jumping
   through the CASE table to the ENTS of the next routine, which traps. That trap is known only
   from the emulator, so `FALL` is not built: the C back end writes `planc_stop` with a message
   at the place with no RET (`end_unreached`, `BUGS.md` H17). No fact is needed for it.

Each step: a unit case in `planc_unit_tests` that compiles a probe with `--emit c` and checks the fact
in the C text, the probes on the `e2e_host` list, all gates.
