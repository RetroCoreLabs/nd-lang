# Bug Report: Silent String Constant Label Loss in Large Translation Units

## Status: RESOLVED (cannot reproduce as of 2026-03-12)

Reported by BSD kernel team. Could not reproduce with synthetic test cases
(5655 lines of asm, 331 strings). The kernel team re-stitched the original
split trap.c (2817 lines of asm) and confirmed labels are no longer lost
with the current compiler. Likely fixed as a side effect of Fix #76
(char pointer array type corruption in clocal NAME handler, commit d78bc01)
or the variable frame convention changes.

## Summary

When a single C source file generates approximately >1500 lines of assembly,
PCC silently drops .data section string constant labels. The generated code
references these labels via `lda [.word Lxxx]` but the corresponding `Lxxx:`
labels with string data are never emitted.

## Reproduction (as reported)

- File: `trap.c` (~1100 lines of C, ~1823 lines of assembly)
- Contains: switch returning 11 string constants, 107-entry struct initializer
  array (`sysent[107]`), ~15 functions with printf() calls
- Result: 23 string constant labels referenced but never emitted
- Only one `.data` directive in output (for a global int variable)
- No compiler errors or warnings

## Workaround

Split the source file into two smaller translation units. When `trap.c` was
split (~600 lines each), both files compiled correctly with all strings present.

## Investigation Results

### String emission mechanism (cc/ccom/symtabs.c)

PCC defers string emission to end-of-compilation via `strprint()`:

1. `strend()` creates symtab for each unique string, adds to `strpole` linked list
2. During pass2 node conversion, `p2tree()` sets `SASG` flag on strings it
   processes (trees.c:2929)
3. At end of compilation, `strprint()` (symtabs.c:656) iterates `strpole` and
   ONLY emits strings where `SASG` is set
4. `strprint()` is called from `main()` (main.c:349) only if `!nerrors`

### Where SASG gets set

- `trees.c:2929` - in `p2tree()`, when ICON/NAME references a SSTRING symbol
  with `sclass==STATIC && slevel>0` (main path for expression-level strings)
- `init.c:286,759,1291` - during static/global initialization
- `cgram.y:1674` - variable declarations with initializers

### What we checked

- No fixed-size buffer for string storage (uses patricia trie + linked list)
- `strpole` linked list is never reset or truncated
- `getlab()` returns plain `int`, no overflow at these sizes
- `NO_STRING_SAVE` is NOT defined for ND100 target
- cc2 peephole optimizer passes non-function lines through verbatim

### Synthetic reproduction attempt (FAILED)

Created an 862-line C file with 30 functions returning 11 string constants
each (331 total strings), plus 107-entry struct initializer and 20 compute
functions. Generated 5655 lines of assembly. All 743 referenced labels were
correctly defined. All strings were emitted.

### Possible causes (not yet confirmed)

1. **SASG not set for specific string usage patterns** - Some code path in
   the pass1->pass2 pipeline may skip `p2tree()` for certain string nodes.
   For example, if `cftnsp == NULL` when a string node is processed,
   `send_passt()` silently drops the IP_NODE (trees.c:3220-3227), so
   `p2tree()` never runs and SASG is never set on those strings.

2. **Interaction between initializers and expression strings** - The
   107-entry `sysent[]` initializer generates many interpass nodes. If some
   resource is exhausted during initializer processing, subsequent function
   compilation might be affected.

3. **Platform-specific issue** - The BSD kernel build environment may use
   different flags or preprocessing that changes the compilation flow.

## Next Steps

1. Get the actual `trap.c` file from the BSD kernel team to reproduce exactly
2. Add `-Xdebug` / `-xdebug` flags to trace which strings get SASG set
3. If reproduction succeeds, bisect which function/string triggers the loss
4. Check if the issue is in ccom output vs. cc2 transformation (test without cc2)

## Possible Fixes (once root cause confirmed)

### Option A: Set SASG unconditionally in strst()

In `cc/ccom/symtabs.c`, add `sp->sflags |= SASG` in `strst()` after line 608.
This marks all strings for emission when they're created, rather than waiting
for p2tree() to mark them. Strings are only created when used, so no waste.

### Option B: Remove SASG check in strprint()

Change `strprint()` to emit all strings in `strpole` regardless of SASG.
Less precise but guaranteed to work.

### Option C: Fix the specific pipeline gap

If a specific code path is found that skips p2tree(), add SASG marking there.

## Files Involved

- `cc/ccom/symtabs.c:580-665` - strst(), strend(), strprint()
- `cc/ccom/trees.c:2920-2934` - p2tree() ICON/NAME SASG marking
- `cc/ccom/trees.c:3220-3227` - send_passt() NULL cftnsp guard
- `cc/ccom/main.c:346-351` - strprint() call site
- `cc/ccom/init.c:286,759,1291` - initializer SASG marking
