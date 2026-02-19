# nd100-pcc Bug: Initialized variables emit no data

## Symptom

Every initialized global or static variable silently loses its initialization
values. Only the label is emitted; no `.word` or `.byte` directives follow.

```c
static int arr[] = { 1, 2, 3 };
int scalar = 42;
static char c = 'x';
```

Generated assembly (all cases):
```asm
.data
_arr:
.text          /* ← no .word directives, data is gone */
```

All storage classes (`static`, `extern`), all types (`int`, `char`, scalars,
arrays), and all initializer forms are affected.
BSS variables (no initializer) work correctly — this is a data-emission bug only.

## Root Cause

**File:** `arch/nd100/local.c`, line 443 — function `ninval()`

```c
int
ninval(CONSZ off, int fsz, P1ND *p)
{
    switch (p->n_type) {
    case FLOAT:
    case DOUBLE:
    case LDOUBLE:
        cerror("ninval");
    }
    return 1;      /* ← BUG */
}
```

### How the pcc framework works

The generic data-emitter lives in `cc/ccom/init.c`, function `inval()`,
line 260:

```c
if (ninval(off, fsz, p))
    return;   /* arch handled it — skip generic emission */

/* generic path: emit .word / .byte / .short via astypnames[] */
printf(PRTPREF "%s ", astypnames[t]);
...
```

`ninval()` is an architecture hook with this contract:
- Return **`1`** — "I already emitted the value myself; skip generic emission."
- Return **`0`** — "I didn't handle it; use the generic path."

The generic path uses `astypnames[]` (also in `init.c`, line 227):

```c
char *astypnames[] = { 0, 0,
    "\t.byte",  "\t.byte",    /* CHAR, UCHAR  */
    "\t.short", "\t.short",   /* SHORT, USHORT */
    "\t.word",  "\t.word",    /* INT, UINT    */
    "\t.long",  "\t.long",    /* LONG, ULONG  */
    "\t.quad",  "\t.quad",    /* LONGLONG, ULONGLONG */
    ...
};
```

The nd100 `ninval` unconditionally returns `1` for every non-float type
**without printing anything**. The generic `inval()` believes the value was
emitted and skips its own printing. No data appears in the output.

## Reference: Working pdp11 Implementation

`arch/pdp11/local.c`, line 339, `ninval()`:

```c
int
ninval(CONSZ off, int fsz, NODE *p)
{
    TWORD t = p->n_type;
    switch (t) {
    case LONGLONG:
    case ULONGLONG:
        /* split 64-bit value into two 32-bit halves, recurse */
        ...
        break;
    case LONG:
    case ULONG:
        /* split 32-bit value into two 16-bit octal words */
        printf("%o ; %o\n", (glval(p) >> 16) & 0xffff, glval(p) & 0xffff);
        break;
    case FLOAT: case DOUBLE: case LDOUBLE:
        /* emit float bit patterns */
        ...
        break;
    default:
        return 0;   /* INT, SHORT, CHAR, PTR — let generic path handle */
    }
    return 1;
}
```

The pdp11 only returns `1` for types that need architecture-specific splitting
(32-bit and 64-bit values that must become multiple 16-bit words). For
`INT`, `SHORT`, `CHAR`, and pointers it returns `0`, letting the generic
`inval()` emit `\t.word VALUE` via `astypnames[INT]`.

## Fix

In `arch/nd100/local.c`, replace the stub `ninval()` with a proper
implementation that returns `0` for types the generic path can handle
(`INT`, `UINT`, `SHORT`, `USHORT`, `CHAR`, `UCHAR`, pointers), and
returns `1` only for types that need manual splitting:

```c
int
ninval(CONSZ off, int fsz, P1ND *p)
{
    TWORD t = p->n_type;

    switch (t) {
    case LONGLONG:
    case ULONGLONG: {
        /* Split 64-bit value into four 16-bit .word directives */
        long long v = (long long)glval(p);
        printf("\t.word %ld\n", (long)((v >> 48) & 0xffff));
        printf("\t.word %ld\n", (long)((v >> 32) & 0xffff));
        printf("\t.word %ld\n", (long)((v >> 16) & 0xffff));
        printf("\t.word %ld\n", (long)(v & 0xffff));
        return 1;
    }
    case LONG:
    case ULONG: {
        /* Split 32-bit value into two 16-bit .word directives */
        long v = (long)glval(p);
        printf("\t.word %ld\n", (v >> 16) & 0xffff);
        printf("\t.word %ld\n", v & 0xffff);
        return 1;
    }
    case FLOAT:
    case DOUBLE:
    case LDOUBLE:
        cerror("ninval: floating-point initializers not implemented");
        return 1;
    default:
        /* INT, UINT, SHORT, USHORT, CHAR, UCHAR, pointers:
         * let generic inval() emit via astypnames[] (".word", ".byte", etc.) */
        return 0;
    }
}
```

Note: `astypnames[INT]` is `"\t.word"` and `astypnames[CHAR]` is `"\t.byte"`,
which are valid nd100 assembler directives, so the generic path works
correctly for 8- and 16-bit types once `ninval` gets out of the way.

## Workaround (until fixed)

Avoid initialized `static` or global variables in target code.
Compute values at runtime or use hardcoded comparisons instead:

```c
/* Instead of: static int name[] = { 'u', 'n', 'i', 'x', 0 }; */
static int
is_unix(int *s)
{
    return s[0] == 117 && s[1] == 110 && s[2] == 105 && s[3] == 120;
}
```
