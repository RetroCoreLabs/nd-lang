# nd500-gentest - source notes

The user manual is
[../../docs/toolchain/tools/ND500-GENTEST.md](../../docs/toolchain/tools/ND500-GENTEST.md).

## Files

| File | Contents |
|------|----------|
| `nd500-gentest.c` | The whole tool: line-based JSON field reader (`extract_field()`), operand selection (`generate_operand()`), expected-value calculation (`calculate_expected()`), self-checking test blocks for MOVE, ARITHMETIC and LOGICAL (`generate_test_block()`), single-line output for the other classes (`generate_instruction()`), and `main()` |
| `Makefile` | Builds `nd500-gentest` and copies it to `bin/` at the repo root |

`process_json()` in `nd500-gentest.c` is an older single-file generator that
`main()` does not call.

## Build

```bash
cd src/nd500-gentest
make          # build and copy to ../../bin/nd500-gentest
make clean    # remove the binary and object file
```

Plain C99 (`-std=c99`), no libraries.

## Usage

```
nd500-gentest <input.json> [output_dir]
```

Input is the output of `nd500-opcodes -f json`. See the manual for the output
layout.

## See also

- [../../docs/development/ASM-GEN-RULES.md](../../docs/development/ASM-GEN-RULES.md) - assembly syntax rules for generated code
- [../nd500-opcodes/README.md](../nd500-opcodes/README.md) - produces the JSON input
