# ON OVERFLOW on the ND-100: what PLANC-100 F writes, and what ours writes now

Measured 2026-10-19 on the real PLANC-100 F, BRF-LINKER and PLANC-1BANK library under nd100x
(`tools/oracle/run-probes100.sh`). Evidence: the linker's `LIST-BRF-CODE` of each object, and
what each program prints. 26 probes `tests/oracle100/OV0` to `OVQ` (sources, `.diag`, `.out`);
the real objects and program files are in `tests/nd100-golden`.

## Rule

With an `ON OVERFLOW` handler in force, the instruction of an operator of the source is
followed by `BSKP ZRO SSQ` (175040B) and `JPL handler`. Behind the `RDIV ST` of a division
`BSKP ONE SSZ` (175230B) comes first. The handler is in force from its `ENDON` to the end of
the routine, and in the body of a handler that stands later. Its own body has no test. The
statement goes on with the A the handler left (OV1 prints 1000 for `g`).

| operator | instruction, then the test | probes |
|---|---|---|
| `+`, `-` (INTEGER) | `ADD`, `SUB`, `AAA`, also with an element operand (`ADD ,B` behind `LDA ,X I`) | OV1, OV2, OV8, OVA, OVF, OVG, OVI |
| `*` | `MPY`; by 2 `SHA 1` | OV3, OV9, OVE, OVL, OVN |
| `/` | `RDIV ST`, with the two-skip test | OV4, OVC |
| INTEGER4 `+`, `-` | `RADD ADC SL DA` | OVK |
| `MOD`, minus sign, `ABS`, `SHIFT`, `**`, INTEGER4 `*` `/` | none | OV5, OV6, OV7, OVB, OV0, OVK |
| step of a FOR | `COPY AD1 SX DA`, none | OVL |

Other results: a handler out of reach of `JPL` is reached with `JPL I` through a word of the
list (OVH); a ROUTINEERROR handler and an OVERFLOW handler in one routine do not meet (OVM);
with the OVERFLOW handler first, the body of a later ROUTINEERROR handler is tested (OVQ);
the register memory is not given up across the test (`STA I g ; AAA 1`, OVJ).

## Built

`ovf_after` and `ovf_test` (`src/be-nd100/emit100_on.inc`), called after `binary` in `eval`
and at the end of `long_work`; `ir_stmt.handler` = 2 marks the handler (`src/fe/lower.c`,
`src/ir/ir.h`). The test is written behind the LAST instruction of the operator, and only if
that instruction is one of the measured ones; else the unit is refused by name. All 26 probes
equal the real object (`tools/oracle/nd100-diff/cmp.sh`) and are on the `must` list of
`e2e_nd100`.

## Not measured, refused

`u + u` (`RADD SA DA`), `v + 1` with v in T (`COPY AD1`), a division by a power of two, an
INTEGER4 operator with a constant, `++`, an index that is worked out, a handler body that
holds a waiting value. Listed in `BUGS.md` D31.
