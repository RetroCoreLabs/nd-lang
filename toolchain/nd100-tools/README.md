# nd100-tools

Development tools for the Norsk Data ND-100 minicomputer, targeting the a.out16 object file format and bare-metal execution.

## Components

| Tool | Description |
|------|-------------|
| [nd100-ld](nd100-ld/) | Two-pass linker for a.out16 object files |
| [nd100-dump](nd100-dump/) | a.out16 object file and executable inspector |
| [nd100-dis](nd100-dis/) | ND-100/ND-110 disassembler (a.out16, BPUN, raw binary) |
| [nd100-libc](nd100-libc/) | Minimal C standard library for bare-metal ND-100 |
| [nd100-mkfs](nd100-mkfs/) | ~~SMD boot block and disk image creator~~ **(deprecated, use nd-bsd mkfs (the nd-bsd repository))** |

## Prerequisites

The host tools (nd100-ld, nd100-dump, nd100-dis) build with any standard C compiler. The nd100-libc library requires the full ND-100 cross-compilation toolchain:

| Tool | Default Path | config.mk Variable |
|------|--------------|--------------------|
| C preprocessor (PCC) | `~/repos/nd100-pcc/cc/cpp/nd100-nd-bsd-cpp` | `ND100_CPP` |
| C compiler (PCC) | `~/repos/nd100-pcc/cc/ccom/nd100-nd-bsd-ccom` | `ND100_CC` |
| Assembler | `nd100-as` (from PATH, or `~/repos/norsk_data/nd100-as/nd100-as`) | `ND100_AS` |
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

## Installing

```bash
sudo make install                        # Install to /usr/local (default)
sudo make install PREFIX=/opt/nd100      # Install to custom prefix
```

Supports `DESTDIR` for staged/packaging installs:

```bash
make install DESTDIR=/tmp/staging PREFIX=/usr/local
```

### Installed files

With the default `PREFIX=/usr/local`:

| File | Destination |
|------|-------------|
| `nd100-ld` | `/usr/local/bin/nd100-ld` |
| `nd100-dump` | `/usr/local/bin/nd100-dump` |
| `nd100-dis` | `/usr/local/bin/nd100-dis` |
| `libc.a` | `/usr/local/lib/nd100/libc.a` |
| CRT objects | `/usr/local/lib/nd100/*.o` |
| libc headers | `/usr/local/include/nd100/*.h` |

### What are these files and why do I need them?

#### Host tools (`/usr/local/bin/`)

These are ordinary Linux programs that run on your PC. They read and write ND-100 binary files but do not run on the ND-100 itself.

- **nd100-ld** -- The linker. It takes `.o` object files produced by the assembler and combines them into a single executable that the ND-100 (or the nd100x emulator) can run. Think of it as the glue that turns individually compiled pieces into one program.

- **nd100-dump** -- An inspector for ND-100 object files. It lets you look inside `.o` and executable files to see their headers, symbols, relocations, and raw data. Useful for debugging build problems or understanding what the compiler/assembler produced.

- **nd100-dis** -- A disassembler. It takes an ND-100 binary and shows you the human-readable assembly instructions. Useful for verifying compiler output or reverse-engineering existing programs.

#### C library -- libc (`/usr/local/lib/nd100/libc.a`)

**This is a bare-metal library.** It runs directly on ND-100 hardware (or the nd100x emulator) with no operating system underneath. All I/O goes straight to hardware via IOX instructions to the emulator's virtual terminal. It is **not** the BSD kernel's userspace libc -- the nd-bsd project has its own C library that makes system calls. This libc exists to validate the PCC cross-compiler and to let you write and test standalone ND-100 programs without needing a working OS.

When you write C code that calls `printf()`, `strlen()`, `malloc()`, or any other standard function, the actual implementation of those functions has to come from somewhere. That somewhere is **libc** -- the C standard library.

`libc.a` is a static library archive containing pre-compiled implementations of standard C functions for the ND-100. The linker searches it to resolve any standard library calls your program makes. You reference it with `-lc` on the linker command line.

**What is inside libc.a:**

| Category | Functions |
|----------|-----------|
| stdio | `printf`, `sprintf`, `puts`, `putchar`, `getchar`, `fputs`, `fgets` |
| string | `strlen`, `strcpy`, `strcmp`, `strcat`, `strchr`, `memcpy`, `memset`, `memcmp`, `memmove` |
| stdlib | `atoi`, `itoa`, `abs`, `malloc`, `free`, `exit`, `rand`, `div` |
| ctype | `isalpha`, `isdigit`, `toupper`, `tolower`, and friends |
| assert | `assert()` |

#### CRT objects -- C Runtime (`/usr/local/lib/nd100/*.o`)

Before your `main()` function can run, the machine needs startup code that initializes the CPU state, sets up the stack, and calls `main()`. After `main()` returns, something needs to halt the machine cleanly. This startup and support code is called the **CRT (C Runtime)**.

Unlike libc (which is a single archive the linker searches on demand), the CRT objects must always be linked explicitly and in order, before your program code. They are the foundation that every C program on the ND-100 needs.

| Object | What it does |
|--------|-------------|
| `crt0.o` | **Program entry point.** The very first code that runs when the machine starts your program. It initializes the stack, calls `main()`, and handles program exit. |
| `crt0_helper.o` | Helper for `crt0` that bridges the assembly entry point to C code, calling `exit()` after `main()` returns. |
| `csav.o` | **Function prologue.** Every compiled C function begins by calling `csav` to save registers and allocate its stack frame. Without this, function calls would corrupt registers. |
| `cret.o` | **Function epilogue.** The counterpart to `csav`. Every function ends by calling `cret` to restore registers and return to the caller. |
| `__lsh.o` | 32-bit left shift helper. The ND-100 CPU has no native 32-bit shift instructions, so the compiler calls this helper when shifting `long` values left. |
| `__rsh.o` | 32-bit arithmetic right shift helper (preserves sign bit). |
| `__ursh.o` | 32-bit logical right shift helper (shifts in zeros). |
| `cptr_add.o` | Char pointer addition. On the ND-100, `char *` is a 2-word (32-bit) value because the CPU is word-addressed. This helper does the byte-level arithmetic needed for `ptr + n` on character pointers. |
| `cptr_sub.o` | Char pointer subtraction. Same idea -- handles `ptr - n` and `ptr1 - ptr2` for character pointers. |

A typical link command looks like this:

```bash
nd100-ld -o hello.out \
    crt0.o csav.o cret.o __lsh.o __rsh.o __ursh.o cptr_add.o cptr_sub.o \
    hello.o -lc
```

The CRT objects come first (they set up the runtime), then your program (`hello.o`), then `-lc` pulls in any standard library functions you called.

#### libc headers (`/usr/local/include/nd100/*.h`)

Header files are what let you use library functions in your C source code. When you write `#include <stdio.h>`, the compiler reads the header to learn the names and argument types of functions like `printf()`. Without headers, the compiler would not know these functions exist.

| Header | What it provides |
|--------|-----------------|
| `stdio.h` | `printf`, `sprintf`, `puts`, `putchar`, `getchar` |
| `string.h` | `strlen`, `strcpy`, `strcmp`, `memcpy`, `memset`, etc. |
| `stdlib.h` | `atoi`, `abs`, `malloc`, `free`, `exit`, `rand` |
| `ctype.h` | `isalpha`, `isdigit`, `toupper`, `tolower`, etc. |
| `stddef.h` | `NULL`, `size_t`, `ptrdiff_t` |
| `stdarg.h` | `va_start`, `va_arg`, `va_end` (variadic function support) |
| `limits.h` | `INT_MAX`, `CHAR_BIT`, and other machine limits |
| `errno.h` | Error codes |
| `assert.h` | `assert()` macro |
| `nd100/iox.h` | IOX device register addresses (hardware I/O) |
| `nd100/types.h` | ND-100-specific type definitions |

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
