# Calls through a routine pointer, and routines inside routines, on the ND-100: what the real PLANC-100 F does (E10)

Measured 2026-10-19 on the real PLANC-100 F, the real BRF-LINKER and the real PLANC-1BANK library
(`tools/oracle/run-probes100.sh`; probes made by `tools/oracle/probes100/genp15.py`, families NQ and NR). Each probe has
`NAME.PLNC`, `NAME.diag` and `NAME.out` in `tests/oracle100`; the real object and program file are in
`tests/nd100-golden`.

## 1. A pointer that is a local or a parameter (NQ)

| Probe | What it has | Ours |
|---|---|---|
| NQ1 | the pointer is a local of a routine, one parameter | the real object |
| NQ2, NQ7 | the pointer is a parameter; one parameter; called twice, the second with `g + 1` | the real object |
| NQ3, NQ4 | no parameters, a parameter pointer and a local pointer, called twice | the real object |
| NQ5, NQ6 | two parameters, one of them WRITE; a parameter pointer, and a local pointer with local variables | the real object |
| NQ8 | the value of the call (`IND(q)(3) + 1 =: g`, q a parameter): prints 4, the manual gives 7 | refused by name (wrong code, `BUGS.md` D44) |
| NQ9, NQA | an in-value: `IND(mp)(5)` is `ILLEGAL DATA TYPE`; `(5) IND(mp)` compiles and passes no in-value (prints 303) | refused by name (`real-compiler-faults.md` 1.28) |

NQ1 to NQ7 were already right: the back end loaded the pointer with `LDX I p` for a data-element of the module and `LDX ,B d` for
a local or a parameter (`place_op`) and nothing in it needed a change. They were only never measured. NQ8 is the same fault
as NP2, NP4, NP5, NP7 (`real-compiler-faults.md` 1.21).

## 2. A routine inside a routine (NR)

| Probe | What it has | Ours |
|---|---|---|
| NR1, NR5 | an array, a BYTES parameter of the inner routine | the real object |
| NR6 | the array parameter of the outer routine passed on to the inner one | the real object |
| NR7 | an array and then a WRITE parameter | the real object |
| NR8 | an INTEGER4 parameter, no value | the real object |
| NR2, NR9 | an INTEGER4 value (with an INTEGER4 parameter; with an INTEGER parameter) | the real object |
| NR3 | the inner routine calls the OUTER routine (`JPL I` through the address word, as any other call) | the real object |
| NR4 | a routine inside a routine inside a routine: innermost code first, then the middle one, then the outer one; the link words of the three are -171, -172 and the outer frame | measured, refused by name |

Rules: an array or BYTES argument of an inner routine is `... LDT * ; STF ,B d` into the frame of the outer routine (the same three
words as for an ordinary routine, but through B and not through X: NR1 511); a 32-bit argument is `STD ,B d`; a 32-bit out-value is in A,D
as always and the inner routine ends with the same `SAD SHR 20` widening (NR9). Built in `call_routine`
(`emit100_routines.inc`; `desc_b` in `emit100.c` and `desc_store` in `emit100_data.inc`).

One fault of OURS found on the way and closed: a call of the outer routine from inside the inner one was written as a jump to the
outer routine's entry label, which the code of the inner routine does not have; the object could not be made (`aout2brf` said the
name `Ll4` cannot be written). `callee == em->rt` is the outer routine while an inner one is written, so it is now taken for the
self call only outside an inner routine.

Not measured, still refused by name: a text as the argument of an inner routine, a WRITE or READ WRITE 32-bit parameter and a 32-bit
in-value of an inner routine, a handler, a FOR over a list, a local array or a store into BYTES in a routine that has an inner routine,
ERRETURN, MONITOR_CALL, a routine inside a routine inside a routine (NR4: measured, not built).
