# ND-100 C Standard Library (libc)

A minimal C standard library for the Norsk Data ND-100 minicomputer,
targeting bare-metal execution without an operating system.

## Architecture

The ND-100 is a 16-bit word-addressed big-endian minicomputer from
Norsk Data (1970s-80s). Key characteristics:

- 16-bit `int`, 32-bit `long`, 48-bit `float`/`double`
- Word-addressed memory (chars packed 2 per word)
- 32-bit char pointers (TX register pair)
- No hardware stack pointer; software-managed via B register
- All registers are caller-saved

See `docs/ND100-ABI.md` for the complete ABI specification.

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
nd100-ld -o prog.out build/crt/crt0.o build/crt/csav.o build/crt/cret.o \
    prog.o -L lib -lc
```

The CRT objects must be linked before program objects. The library is
searched via `-lc` for remaining undefined symbols.

## Running on Emulator

```sh
nd100x -b aout -i prog.out
```

## Testing

```sh
make test
```

## Library Contents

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

### Functions

**stdio**: putchar, getchar, puts, printf, sprintf
**string**: strlen, strcpy, strncpy, strcmp, strncmp, strcat, strncat,
strchr, strrchr, memcpy, memset, memcmp, memmove
**stdlib**: abs, atoi, itoa, div, malloc, free, rand, srand, exit, abort
**ctype**: isalpha, isupper, islower, isdigit, isxdigit, isalnum,
isspace, ispunct, isprint, iscntrl, isgraph, toupper, tolower

## License

BSD 3-Clause. See [LICENSE](../LICENSE).

## Related Tools

- [nd100-ld](../nd100-ld/) - Linker for a.out16 object files
- [nd100-dump](../nd100-dump/) - a.out16 object file inspector
- [nd100-dis](../nd100-dis/) - ND-100/ND-110 disassembler
