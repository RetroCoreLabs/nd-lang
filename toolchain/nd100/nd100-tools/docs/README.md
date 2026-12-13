# ND-100 Tools Documentation

## Documents

| Document | Description |
|----------|-------------|
| [ND-100 PCC Calling Convention and Stack Frame Layout](nd100-calling-convention.md) | Complete reference for the ND-100 PCC calling convention. Covers register roles (A, D, T, X, B, L), the `csav` prologue with annotated code and frame placement formula, the `cret` epilogue walkthrough, stack frame layout diagram (saved state, NNN tag, locals, outgoing args), incoming argument access for both non-leaf (B+2, B+3...) and leaf functions (dynamic 6-instruction prolog), outgoing argument placement at B-(NNN+1), initial frame setup for kernel boot, trap handlers, and user `crt0`, the syscall convention via MON instruction with register loading and error return, LEAF_ARGS/SYSCALL macros from SYS.h, long (32-bit) A:D pair values, 2-word char pointer T:X representation, stack growth direction, a complete example call chain across 3 nested calls, and an implementation file reference table. |
