# Bug Report: .comm symbols emitted as BSS instead of COMMON

**Date:** 2026-03-15
**Component:** nd100-as (assembler), not nd100-ld
**Impact:** Kernel build requires extensive Makefile sed hacks to strip
duplicate `.comm` directives

## Problem

When nd100-as processes a `.comm` directive, it emits the symbol with
type `N_BSS` (0x04) instead of `N_UNDF|N_EXT` (0x21) with value = size.

This causes nd100-ld to treat `.comm` symbols as defined BSS symbols.
When two object files both include the same header that declares a global
variable, both get `.comm _varname,size` from PCC, and the linker reports
"multiply defined".

## Reproducer

```asm
; test_comm.s
.text
.globl _foo
_foo:
    exit
.comm _bar,4
.comm _baz,2
```

```sh
nd100-as -u -o test_comm.o test_comm.s
nd100-dump -s test_comm.o
```

**Actual output:**
```
  0     0000000   0x0022   TEXT|EXT    _foo
  1     0000001   0x0004   BSS         _bar    <-- WRONG: should be N_UNDF|N_EXT
  2     0000005   0x0004   BSS         _baz    <-- WRONG: should be N_UNDF|N_EXT
```

**Expected output:**
```
  0     0000000   0x0022   TEXT|EXT    _foo
  1     0000004   0x0021   UNDF|EXT   _bar    <-- value = size (4 words)
  2     0000002   0x0021   UNDF|EXT   _baz    <-- value = size (2 words)
```

## a.out COMMON symbol convention

In the Unix a.out format, `.comm` (common/tentative) symbols are encoded as:

- **Type:** `N_UNDF | N_EXT` (0x01 | 0x20 = 0x21)
- **Value:** The requested size (in bytes or words, depending on the platform)
- **Semantics:** The linker merges all common definitions of the same symbol,
  keeping the maximum size, and allocates BSS space for the final merged symbol.

This is how the PDP-11 `as` and `ld` handle `.comm`. Our nd100-ld already
has the merging logic (symbol.c lines 83-85, 115-119) -- it just never
gets triggered because nd100-as sends BSS type instead of UNDF.

Reference: PDP-11 as source `usr/src/bin/as/as21.s`, `.comm` handler
emits type 0x21 (N_UNDF|N_EXT).

## Where to fix

**nd100-as**, in the `.comm` directive handler:

1. Parse `.comm symbol,size`
2. Emit symbol table entry with:
   - `n_type = N_EXT | N_UNDF` (0x21)
   - `n_value = size`
3. Do NOT allocate BSS space for the symbol
4. Do NOT count it toward BSS segment size

Currently the assembler appears to:
1. Allocate BSS space at the current BSS offset
2. Emit the symbol as `N_BSS` with value = BSS offset
3. Advance the BSS pointer by size

## Impact on kernel build

The kernel Makefile currently has two sed hacks to work around this:

1. `STRIP_PROC_COMM` -- strips `.comm` for proc table symbols that are
   defined with initializers in sched.c but declared in proc.h headers
   included by every file.

2. `STRIP_UPSTREAM_COMM` -- strips ALL `.comm` from upstream BSD sys/*.c
   files to avoid conflicts with existing kernel globals.

3. `FIXCOMM` -- an awk script that adds `.globl` before every `.comm`
   because the assembler emits `.comm` as local BSS (not external).

All three of these hacks become unnecessary once nd100-as emits `.comm`
as proper common symbols (N_UNDF|N_EXT with value=size).

## Verification

After the fix:

```sh
# Two files both declaring .comm _nproc
echo '.comm _nproc,1' > a.s
echo '.comm _nproc,1' > b.s
echo '.text' >> a.s
echo '.text' >> b.s
nd100-as -u -o a.o a.s
nd100-as -u -o b.o b.s
nd100-ld -o out.o a.o b.o   # Should succeed (merge common symbols)
nd100-dump -s out.o          # Should show single _nproc in BSS
```

Currently this fails with "multiply defined". After the fix it should
succeed, with a single `_nproc` allocated in BSS.
