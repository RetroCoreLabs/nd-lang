# ADDR of a component behind a pointer and of a component of an element of an array of records (PLAN.md D11, BUGS.md PD3)

Measured 2026-10-19 on PLANC-500 G under nd500x, probes `tests/oracle/be/AE17`, `AE19`, `AE21`,
`AE22` (the real listings and objects in `tests/bytes/golden`, the real domains in
`tests/ndlink/order`, the run output as `.out`). All four are now byte for byte the real object and
domain, and run natively (`e2e_host`).

## What the real compiler does

The component is a word (`Wn LADDR`) or a halfword (`Hn LADDR`); the record `pair` has `f`, `g`
(INTEGER, bytes 0 and 4) and `h` (INTEGER2, byte 8).

| Source | Real code | Probe |
|---|---|---|
| `ADDR(rp.g) =: ip`, a register holds `rp` | `W4 LADDR W3.4B` (the register of the pointer is the base) | AE17 |
| `ADDR(rp.f)`, a register holds `rp` | `W2 LADDR W1.0B` | AE21 |
| `ADDR(rp.g)`, no register holds `rp` | `R := rp; W2 LADDR R.4B` | AE21 |
| `ADDR(rp.h)` | `R := rp; H2 LADDR R.10B` | AE21 |
| `ADDR(ra(2).g)`, `ra(3).f`, `ra(1).h` | `W3 := 24B; BY RLADDR ra(W3); W3 LADDR R.4B` | AE19, AE22 |
| `ADDR(ra(k).g)`, `ra(k + 1).f` (index worked out) | `W2 := k; W2 * 10B; BY RLADDR ra(W2); W3 LADDR R.4B` | AE22 |

Register rule for an element: with a constant index (the front end has multiplied it by the size
of a record) the register of the address is given out first and the index is loaded into the SAME
register (it loses its stamp, as for a record inside a record, `asm_place`); with an index that is
an operation, the index is worked out first, waits in its register, `BY RLADDR` uses it up, and the
address goes to the next register given out.

## What was built (`src/be-nd500/regs.inc`)

- `addr_known`: a word or halfword component behind a pointer that is a data-element, and of an
  element of an array of records, is known (the front end is unchanged).
- `addr_lazy` / `addr_load`: the branch for a component of an element described above; the
  component behind a pointer takes the prefix `W` / `H` (a record keeps `BY`).

Not measured: a component that is one byte or a record behind such a pointer inside an element;
a pointer that is not a plain data-element (`ADDR(p(i).g)`); ADDR of a component of an element of
an array of records that is a parameter.
