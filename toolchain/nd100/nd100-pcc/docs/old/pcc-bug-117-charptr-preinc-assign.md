# Bug #117: *++charptr = value stores to wrong position

## Summary

`*++p = c` and `*--p = c` on char pointers store the value at the
**old** pointer position instead of the **new** (incremented/decremented)
position.

## Root Cause

Pre-increment `++p` on a char pointer is rewritten by PCC's frontend
(trees.c PLUSEQ handler) to `COMOP(0, ASSIGN(p, PLUS(p, 1)))`.
When `*++p` wraps it in UMUL, the tree becomes:

```
ASSIGN(                              outer: store byte
    UMUL(                            dereference for sbyt
        COMOP(0,                     from PLUSEQ rewrite
            ASSIGN(p, PLUS(p,1))     inner: p += 1 (cptr_add)
        )
    ),
    SCONV(c)                         value to store
)
```

The code generator evaluates the outer ASSIGN's sbyt (byte store)
using T:X registers that still hold the old pointer value, before
the inner ASSIGN's cptr_add runs to increment the pointer.  Result:
the byte is stored at the pre-increment position.

## Fix

In `clocal()` ASSIGN handler (`arch/nd100/local.c`), detect when the
LHS is `UMUL(COMOP(_, ASSIGN(...)))` for a char/uchar type with a
CLASSB (charptr) child.  Extract the COMOP subtree to a TEMP so the
pointer update completes before the byte store.

Pattern match:
- UMUL type is CHAR or UCHAR (byte dereference)
- UMUL child is COMOP with needs_classb type
- COMOP's right child is ASSIGN (pre-inc/dec pattern)
- Post-inc/dec has TEMP as COMOP right child, so does not match

## Affected Patterns

- `*++p = c` (pre-increment with variable or constant RHS)
- `*--p = c` (pre-decrement with variable or constant RHS)
- Both local and global char pointers affected
- `*p++ = c` (post-increment) was NOT affected

## Test Coverage

15 new tests (785-799) covering:
- Post-increment with variable, constant, expression, function return
- Pre-increment with variable (local and global pointers)
- Pre-decrement with variable (local and global pointers)
- Post-decrement with variable
- Two-pointer copy (*dst++ = *src++)
- Loop-based fill patterns
- Cast expressions on RHS
- Multiple variables on RHS
- Struct member char pointer post-increment
- High-bit OR mask pattern (shell MARK)
- Multi-parameter fill

## Files Modified

- `arch/nd100/local.c` - clocal() ASSIGN handler, ~15 lines added

## Files Created

- `tests/nd100/785_charptr_postinc_variable.c` + `.expected` + `.rc` + `.preprocess` + `.linklibs`
- `tests/nd100/786_charptr_postinc_global.c` + `.expected` + `.rc` + `.preprocess` + `.linklibs`
- `tests/nd100/787_charptr_predec_variable.c` + `.expected` + `.rc` + `.preprocess` + `.linklibs`
- `tests/nd100/788_charptr_preinc_variable.c` + `.expected` + `.rc` + `.preprocess` + `.linklibs`
- `tests/nd100/789_charptr_postdec_variable.c` + `.expected` + `.rc` + `.preprocess` + `.linklibs`
- `tests/nd100/790_charptr_postinc_expr.c` + `.expected` + `.rc` + `.preprocess` + `.linklibs`
- `tests/nd100/791_charptr_postinc_twoptr.c` + `.expected` + `.rc` + `.preprocess` + `.linklibs`
- `tests/nd100/792_charptr_postinc_loop.c` + `.expected` + `.rc` + `.preprocess` + `.linklibs`
- `tests/nd100/793_charptr_postinc_cast.c` + `.expected` + `.rc` + `.preprocess` + `.linklibs`
- `tests/nd100/794_charptr_postinc_funcret.c` + `.expected` + `.rc` + `.preprocess` + `.linklibs`
- `tests/nd100/795_charptr_preinc_global.c` + `.expected` + `.rc` + `.preprocess` + `.linklibs`
- `tests/nd100/796_charptr_postinc_struct.c` + `.expected` + `.rc` + `.preprocess` + `.linklibs`
- `tests/nd100/797_charptr_postinc_multivar.c` + `.expected` + `.rc` + `.preprocess` + `.linklibs`
- `tests/nd100/798_charptr_predec_global.c` + `.expected` + `.rc` + `.preprocess` + `.linklibs`
- `tests/nd100/799_charptr_postinc_highbit.c` + `.expected` + `.rc` + `.preprocess` + `.linklibs`
- `docs/pcc-bug-117-charptr-preinc-assign.md` (this file)
