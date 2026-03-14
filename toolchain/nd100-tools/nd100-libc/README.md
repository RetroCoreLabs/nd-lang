# ND-100 C Standard Library (libc)

A minimal C standard library for the Norsk Data ND-100 minicomputer,
targeting **bare-metal execution without an operating system**.

## Purpose

This is a standalone testing library for the ND-100 PCC cross-compiler
toolchain. It runs directly on the nd100x emulator without any OS or
kernel. I/O is performed via direct IOX hardware instructions to the
emulator's virtual terminal device.

This library is **not** the BSD kernel's user-space libc. The BSD kernel
project maintains its own C library for user-mode programs running under
SINTRAN or BSD. This library exists solely to:

- Validate that the PCC compiler produces correct code
- Provide a complete compile-link-run test pipeline
- Enable integration testing of compiler features (printf, string ops,
  memory allocation) without requiring a working OS

## Architecture

The ND-100 is a 16-bit word-addressed big-endian minicomputer from
Norsk Data (1970s-80s). Key characteristics:

- 16-bit `int`, 32-bit `long`, 48-bit `float`/`double`
- Word-addressed memory (chars packed 2 per word)
- 32-bit char pointers (TX register pair: T=word addr, X=byte index)
- No hardware stack pointer; software-managed via B register
- All registers are caller-saved

See `docs/ND100-ABI.md` for the complete ABI specification.

## Calling Convention

Functions use a variable-size stack frame. The frame size (NNN) is
stored at `B-1` and is read by `csav` to compute the callee's frame
pointer. Key details:

- **B-1** holds the caller's NNN (frame size in words)
- **AUTOINIT = 16** (1 word), reserving B-1 for the NNN slot
- Locals start at B-2
- Minimum NNN = 62 (runtime helpers use B-43..B-62 as scratch)
- Maximum NNN = 127 (8-bit signed displacement limit)
- Outgoing arguments placed at `B - (NNN + 1)` downward

### Leaf functions (hand-written assembly)

Leaf functions (called via `jpl`, return via `exit`) access arguments
dynamically by reading the caller's NNN from `B-1`:

```asm
    lda ,b -1       # A = caller's NNN
    rinc da          # A = NNN + 1
    copy sa dt       # T = NNN + 1
    copy sb da       # A = B
    rsub st da       # A = B - (NNN + 1) = arg base
    copy sa dx       # X = arg base
    lda ,x 0         # first argument
    lda ,x 1         # second argument (etc.)
```

All 15 hand-optimized leaf functions in this library use this dynamic
argument access pattern.

## Toolchain

This library requires the ND-100 cross-compilation toolchain:

| Tool | Path | config.mk Variable |
|------|------|--------------------|
| C compiler (PCC) | `~/repos/nd100-pcc/cc/ccom/nd100-nd-bsd-ccom` | `ND100_CC` |
| C preprocessor (PCC) | `~/repos/nd100-pcc/cc/cpp/nd100-nd-bsd-cpp` | `ND100_CPP` |
| Assembler | `~/repos/norsk_data/nd100-as/as` | `ND100_AS` |
| Linker | `../nd100-ld/nd100-ld` | `ND100_LD` |
| Emulator | `~/repos/nd100x/build/bin/nd100x` | `ND100_EMU` |

Toolchain paths are configured in the root `../config.mk` and can be overridden.

## Building

```sh
make clean && make
```

This produces:

- `lib/libc.a` - Static library archive
- `build/crt/*.o` - C runtime objects (crt0, csav, cret, helpers)

## Linking a Program

```sh
nd100-ld -o prog.out \
    build/crt/crt0.o build/crt/csav.o build/crt/cret.o \
    build/crt/__lsh.o build/crt/__rsh.o build/crt/__ursh.o \
    build/crt/cptr_add.o build/crt/cptr_sub.o \
    prog.o -L lib -lc
```

The CRT objects must be linked before program objects. The library is
searched via `-lc` for remaining undefined symbols.

## Running on Emulator

```sh
nd100x -b aout -i prog.out
```

Or use the convenient `make run` target:

```sh
make run TEST=tests/test_hello
```

## Testing

```sh
make test                         # run libc's own tests
```

The PCC compiler test suite also has libc integration tests (tests
267-270 and menu_test) that exercise printf, sprintf, puts, string
operations, and recursive calls through the full
compile-link-run pipeline.

## Library Contents

### Implementation Strategy

Performance-critical and I/O functions are hand-optimized in ND-100
assembly. Complex logic (printf formatting, malloc) is written in C
and compiled with PCC.

| Category | Assembly (hand-optimized) | C (compiled) |
|----------|--------------------------|--------------|
| stdio | putchar, getchar, puts | printf, sprintf, fputs, fgets |
| string | strlen, strcpy, strncpy, strcmp, strncmp, strcat, strncat, strchr, strrchr, memcpy, memset, memcmp, memmove | -- |
| stdlib | abs, exit, div_quot, div_rem, div_r, rand, srand | atoi, itoa, malloc |
| ctype | toupper, tolower | isalpha, isdigit, ... (table-based) |
| assert | -- | assert |

### Headers

| Header | Contents |
|--------|----------|
| `stddef.h` | NULL, size_t, ptrdiff_t |
| `limits.h` | INT_MAX, CHAR_BIT, etc. |
| `stdio.h` | putchar, getchar, puts, printf, sprintf |
| `string.h` | strlen, strcpy, strcmp, memcpy, memset, etc. |
| `stdlib.h` | atoi, abs, malloc, free, exit, rand |
| `ctype.h` | isalpha, isdigit, toupper, tolower, etc. |
| `errno.h` | errno, error codes |
| `assert.h` | assert() macro |
| `stdarg.h` | va_start, va_arg, va_end |
| `nd100/iox.h` | IOX device addresses |
| `nd100/types.h` | Machine-specific type definitions |

### CRT (C Runtime) Objects

These are assembled separately and linked before user code:

| Object | Purpose |
|--------|---------|
| `crt0.o` | Program entry point, calls `_main`, handles exit |
| `csav.o` | Function prologue (save registers, allocate frame) |
| `cret.o` | Function epilogue (restore registers, deallocate frame) |
| `__lsh.o` | 32-bit left shift |
| `__rsh.o` | 32-bit arithmetic right shift |
| `__ursh.o` | 32-bit logical right shift |
| `cptr_add.o` | Char pointer addition (byte-level arithmetic) |
| `cptr_sub.o` | Char pointer subtraction |

## I/O Model

Since there is no operating system, all I/O is performed directly
through ND-100 IOX instructions talking to the nd100x emulator's
virtual terminal:

| IOX Address | Function |
|-------------|----------|
| `0305` | Write character to terminal |
| `0306` | Read output status (bit 3 = ready) |
| `0300` | Read character from terminal |
| `0302` | Read input status (bit 3 = data available) |

The emulator's terminal sets bit 7 on input characters. Programs
must mask with `& 127` after `getchar()`.

## License

BSD 3-Clause. See [LICENSE](../LICENSE).

## Related Projects

- [nd100-pcc](https://github.com/RonnyA/nd100-pcc) - PCC cross-compiler for ND-100
- [nd100x](https://github.com/RonnyA/nd100x) - ND-100 CPU emulator
- [nd100-ld](../nd100-ld/) - Linker for a.out16 object files
- [nd100-dump](../nd100-dump/) - a.out16 object file inspector
- [nd100-dis](../nd100-dis/) - ND-100/ND-110 disassembler
