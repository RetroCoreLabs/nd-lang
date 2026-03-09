# nd100-tools

Development tools for the Norsk Data ND-100 minicomputer, targeting the a.out16 object file format and bare-metal execution.

## Components

| Tool | Description |
|------|-------------|
| [nd100-ld](nd100-ld/) | Two-pass linker for a.out16 object files |
| [nd100-dump](nd100-dump/) | a.out16 object file and executable inspector |
| [nd100-dis](nd100-dis/) | ND-100/ND-110 disassembler (a.out16, BPUN, raw binary) |
| [nd100-libc](nd100-libc/) | Minimal C standard library for bare-metal ND-100 |
| [nd100-mkfs](nd100-mkfs/) | ~~SMD boot block and disk image creator~~ **(deprecated, use [nd-bsd mkfs](../nd-bsd/))** |

## Prerequisites

The host tools (nd100-ld, nd100-dump, nd100-dis) build with any standard C compiler. The nd100-libc library requires the full ND-100 cross-compilation toolchain:

| Tool | Default Path | config.mk Variable |
|------|--------------|--------------------|
| C preprocessor (PCC) | `~/repos/nd100-pcc/cc/cpp/nd100-nd-bsd-cpp` | `ND100_CPP` |
| C compiler (PCC) | `~/repos/nd100-pcc/cc/ccom/nd100-nd-bsd-ccom` | `ND100_CC` |
| Assembler | `~/repos/norsk_data/nd100-as/as` | `ND100_AS` |
| Emulator | `~/repos/nd100x/build/bin/nd100x` | `ND100_EMU` |

## Building

```bash
make                # Build all components (nd100-ld, nd100-dump, nd100-dis, nd100-libc)
make nd100-ld       # Build linker only
make nd100-dump     # Build object inspector only
make nd100-dis      # Build disassembler only
make nd100-libc     # Build C library (requires cross-toolchain)
make nd100-mkfs     # Build boot tools (DEPRECATED, use nd-bsd mkfs)
```

## Testing

```bash
make test           # Run all test suites

# Or individually:
cd nd100-ld/tests && ./run_tests.sh      # 59 linker tests
cd nd100-dis/tests && ./run_tests.sh     # 25 disassembler tests
cd nd100-libc/tests && ./run_tests.sh    # libc tests (requires cross-toolchain + emulator)
cd nd100-mkfs && make test               # SMD boot test (DEPRECATED)
```

## Cleaning

```bash
make clean          # Clean all sub-projects
```

## Toolchain Configuration

All external toolchain paths are defined in `config.mk` at the repository root. Each variable uses `?=` so it can be overridden from the environment or on the make command line:

```bash
# Override assembler path for a single build
make ND100_AS=/opt/nd100/bin/as

# Or export for the session
export ND100_AS=/opt/nd100/bin/as
make
```

## Repository Structure

```
nd100-tools/
├── config.mk          Shared toolchain configuration
├── Makefile            Top-level build orchestration
├── nd100-ld/           Linker (src/, lib/, tests/, docs/)
├── nd100-dump/         Object file inspector
├── nd100-dis/          Disassembler (decode.c, nd100-dis.c, tests/)
├── nd100-libc/         C standard library (src/, include/, tests/, docs/)
├── nd100-mkfs/         SMD boot block and disk image tools (DEPRECATED)
└── docs/               Cross-project documentation
```

## License

BSD 3-Clause. See [LICENSE](LICENSE).
