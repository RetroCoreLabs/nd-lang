# ND-500 Toolchain Examples

Five small examples. 01 to 03 are hand-written assembly and are built by `examples/Makefile`;
04 and 05 are C programs with their own Makefiles.

| Directory | Source | What it shows |
|-----------|--------|---------------|
| `01-hello/` | `hello.s` | a single `ret` |
| `02-arithmetic/` | `add.s`, `multiply.s` | load, add and multiply with local and register operands |
| `03-addressing-modes/` | `modes.s`, `constants.s` | stubs only, see below |
| `04-c-math/` | `math.c` | compiling K&R C to ND-500 assembly, see [04-c-math/README.md](04-c-math/README.md) |
| `05-c-kernel/` | `kernel.c`, `locore.c`, `locore.s` | a kernel-style build ending in PSEG/DSEG files, see [05-c-kernel/README.md](05-c-kernel/README.md) |

Build the toolchain first, from the repo root: `make all`. All tools end up in `bin/`.

## Building 01 to 03

From `examples/`:

```bash
make            # assemble the five .s files in 01-03 to .o
make test       # for each .o: header lines from nd500-dump -h and the first 10 lines of nd500-dis
make link       # link each .o with nd500-ld (failures are reported, not fatal)
make demo       # assemble 01-hello and show its header and disassembly
make clean      # remove */*.o and the linked files
```

The `%.o` rule sends the assembler's stderr to `/dev/null` and only checks that the `.o` was
written. CI runs `make all` here as well (with `continue-on-error`).

Single file by hand:

```bash
../bin/nd500-as 01-hello/hello.s -o 01-hello/hello.o
../bin/nd500-dump -a 01-hello/hello.o
../bin/nd500-dis -x 01-hello/hello.o
```

## 01-hello

```asm
.text
_start:
    ret
```

## 02-arithmetic

`add.s`:

```asm
.text
_add:
    w1 := b.20
    w1 + b.24
    ret
```

`w1 := b.20` loads the word at local (B-relative) displacement 20 into W1; `w1 + b.24` adds the word at
displacement 24 to W1.

`multiply.s`:

```asm
.text
_multiply:
    w1 := b.16
    w2 := b.20
    w1 * r2
    ret
```

`w1 * r2` multiplies W1 by register 2. A register used as the source operand is written `rN`.

## 03-addressing-modes

`modes.s` and `constants.s` are three-line stubs: a `.text` directive, a label (`_modes` /
`_constants`) and `ret`. They do not show any addressing mode yet. For the addressing modes and
their encodings see
[../docs/toolchain/assembler/ND500_ASSEMBLER_SYNTAX.md](../docs/toolchain/assembler/ND500_ASSEMBLER_SYNTAX.md)
and [../docs/architecture/ND500_INSTRUCTION_DECODE.md](../docs/architecture/ND500_INSTRUCTION_DECODE.md).

## Object files and executables

- `nd500-as` always writes object files with magic IMAGIC (octal 0411, hex 0x109).
- `nd500-ld` writes ZMAGIC (octal 0413) by default, with text at file offset 2048; with `-i` it
  writes IMAGIC.
- All a.out header, symbol and relocation fields are big-endian. The magic is a 32-bit field at
  offset 0, so an object file starts with the bytes `00 00 01 09`:

  ```bash
  hexdump -C 01-hello/hello.o | head -1
  ```

- Whether a file is an object or an executable is decided by the tools from its relocations and
  undefined symbols, not from the magic number.

Details: [../docs/reference/nd500/AOUT_FORMAT.md](../docs/reference/nd500/AOUT_FORMAT.md).

## Tool documentation

- [../docs/toolchain/tools/](../docs/toolchain/tools/) - `nd500-dump`, `nd500-ld`,
  `nd500-splitseg`, `nd500-symorder`, `nd500-gentest`
- [../src/nd500-dis/README.md](../src/nd500-dis/README.md) - disassembler
- [../src/nd500-as/README_MAP_FILES.md](../src/nd500-as/README_MAP_FILES.md) - assembler map files
- [../docs/architecture/ND500_COMPLETE_REFERENCE.md](../docs/architecture/ND500_COMPLETE_REFERENCE.md) - ND-500 architecture
