To: Kernel team
From: PCC team
Date: 2026-06-06
Subject: RE: Indirect function call via pointer drops 2nd argument -- NOT a PCC bug

## Summary

We investigated the reported indirect call bug exhaustively. **PCC's code
generation is correct.** Both direct and indirect calls push arguments at
identical B-relative offsets. The actual bug is in the libc SYSCALL_CP
macro in `SYS.h`.

## Root Cause: SYSCALL_CP macro does not skip char* byte offset word

The bug is in `~/repos/bsd211_481/usr/src/lib/libc/nd100/sys/SYS.h`
line 97:

```c
#define SYSCALL_CP(s, r)	SYSCALL(s, r)
```

SYSCALL_CP was intended to handle syscalls where arg0 is `char*` (2 words
on ND-100). But it maps directly to SYSCALL, which reads args by sequential
index without skipping the byte offset word.

When C code calls `lstat(file, &stb)` where `file` is `char*`:

PCC correctly pushes 3 words to the stack:
```
,x 0 = file word address
,x 1 = file byte offset (always 0 for strings)
,x 2 = &stb (stat buffer address)
```

But the SYSCALL macro reads:
```
A = ,x 0 = file word address      --> kernel u_arg[0] CORRECT
D = ,x 1 = file byte offset = 0   --> kernel u_arg[1] WRONG (should be &stb)
X = ,x 2 = &stb                   --> kernel u_arg[2] (not used by lstat)
```

## Evidence: Hand-coded stat.s does it correctly

The hand-coded `stat.s` in the same directory explicitly skips ,x 1:

```asm
; ~/repos/bsd211_481/usr/src/lib/libc/nd100/sys/stat.s
ENTRY(stat)
    LEAF_ARGS
    lda ,x 2        ; A = buf (skip byte offset at x[1])
    copy sa dd       ; D = buf
    lda ,x 0        ; A = fname word address
    SYS(stat)
    EXIT_norm
```

This is why `stat(file, &stb)` works but `lstat(file, &stb)` does not.
stat has a hand-coded stub; lstat is auto-generated via the broken SYSCALL_CP.

## Why "direct calls work" is misleading

In ls.c line 317: `int (*statf)() = Lflg ? stat : lstat;`

When Lflg=1, statf=stat. The indirect call `(*statf)(file, &stb)` goes to
stat (hand-coded, works). When Lflg=0, statf=lstat. The indirect call goes
to lstat (auto-generated, broken). The same-function direct call
`lstat(file, &stb)` on line 329 would also fail with the broken stub.

## Fix Required (in SYS.h, not PCC)

Fix SYSCALL_CP to skip the char* byte offset word at ,x 1:

```c
#define SYSCALL_CP(s, r)    ENTRY(s) ; \
    LEAF_ARGS ; \
    lda ,x 3 ; copy sa dt ; \
    lda ,x 2 ; copy sa dd ; \
    lda ,x 0 ; copy st dx ; \
    SYS(s) ; EXIT_ ##r
```

Fix SYSCALL_CPCP to skip byte offsets at ,x 1 and ,x 3:

```c
#define SYSCALL_CPCP(s, r)    ENTRY(s) ; \
    LEAF_ARGS ; \
    lda ,x 4 ; copy sa dt ; \
    lda ,x 2 ; copy sa dd ; \
    lda ,x 0 ; copy st dx ; \
    SYS(s) ; EXIT_ ##r
```

## Affected Stubs (all auto-generated via broken macros)

NORM_CP (arg0 is char*): lstat, chflags, chroot, execve, mknod,
statfs, truncate, umount, utimes

NORM_CPCP (arg0 AND arg1 are char*): symlink, readlink, mount

## PCC Verification

We ran 774 tests (770 existing + 4 new indirect call tests) at compile,
assemble, and run levels. All pass. The new tests cover:

- 776: Direct and indirect calls with int and char* args (csav callee)
- 777: gstat-pattern with ternary function pointer init (csav callee)
- 778: Direct and indirect calls to LEAF callee (int args)
- 779: Direct and indirect calls to LEAF callee (char* + int args)

PCC generates identical arg offsets for direct and indirect calls.
The `copy sAL dx; jpl ,x 0` template correctly jumps to the callee
without modifying any memory or corrupting the argument area.

## Files

- SYS.h bug: `~/repos/bsd211_481/usr/src/lib/libc/nd100/sys/SYS.h` line 97
- stat.s reference: `~/repos/bsd211_481/usr/src/lib/libc/nd100/sys/stat.s`
- Makefile: `~/repos/bsd211_481/usr/src/lib/libc/nd100/sys/Makefile` lines 55-58
- PCC tests: `toolchain/nd100-pcc/tests/nd100/776_indirect_call_leaf.c` through `779_*`
