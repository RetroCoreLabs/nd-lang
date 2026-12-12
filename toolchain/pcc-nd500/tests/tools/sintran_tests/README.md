# SINTRAN Assembler Comparison Files

Five minimal ND-500 assembly files. Each holds one instruction followed by `ret`, one addressing
mode per file. They are meant to be assembled both with `nd500-as` and with the original ND-500
assembler under SINTRAN III, so that the instruction bytes of the two can be compared.

| File | Instruction | Operand type |
|------|-------------|--------------|
| `test_a_local.s` | `w1 := b.20` | local (`b.`) displacement |
| `test_b_record.s` | `w3 := r.40` | record (`r.`) displacement |
| `test_c_constant.s` | `w1 := $42` | constant |
| `test_d_two_operands.s` | `w move $8,b.16` | constant source, local destination |
| `test_e_register.s` | `w1 := r2` | register |

No reference output from the SINTRAN assembler is in the repository, and no script runs these
files. To see what `nd500-as` produces:

```bash
bin/nd500-as tests/tools/sintran_tests/test_a_local.s -o test_a_local.o
bin/nd500-dis -x test_a_local.o
```

`tests/tools/test_assembler_operands.sh` compares an object file produced by another assembler with
`nd500-as` output for `tests/tools/test_operand_bytes.s`, which covers the same addressing modes
and a few more.
