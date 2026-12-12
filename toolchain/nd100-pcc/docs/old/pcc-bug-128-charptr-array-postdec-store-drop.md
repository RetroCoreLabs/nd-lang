# Bug #128: in-place post-decrement of a char*[] element drops its write-back store inside a loop

To: nd100-pcc maintainer
From: ND-100 2.11BSD port
Re: #128 -- `p[i]--;` (p a `char *[]`, i a global int) loses the memory store-back
    when the statement is inside a loop whose condition contains a function call;
    the following read of `p[i]` then reloads the stale (un-decremented) value.

## Summary

An in-place post-decrement applied to an element of a `char *[]` array, indexed by a
global `int`, inside a loop whose controlling expression contains a function call,
miscompiles two ways at once:

1. ccom computes the decremented char* via the `cptr_sub` runtime helper into a scratch
   stack slot and **never stores that value back** to the array element -- the lvalue
   side effect is lost.
2. The immediately-following `if (p[i] < lo)` is lowered by **re-reading `p[i]` from
   memory**, i.e. the original, un-decremented value.

char* on this target is a 2-word value (word address + byte offset); `char *[]` element
access goes through the `cptr_add`/`cptr_sub` helpers. Plain assignment to the element
(`p[i] = q;`) stores back correctly in every context tested -- only the in-place
`p[i]--` (post-dec) drops the store, and only in the loop-with-call context. Straight-line
code, or a loop without a call in its condition, stores back correctly. So this is
context-sensitive register/CSE handling, not a parser/frontend rewrite issue.

## Real-world impact

2.11BSD `/bin/pr` (`usr/src/bin/pr.c`, function `print`) uses the classic
peek-then-back-up idiom:

```c
    colp[ncol] = bufp = buffer;
    ...
    while (mflg&&nofile || (!mflg)&&tpgetc(ncol)>0) {   /* tpgetc() consumes one char */
        if (mflg==0) {
            colp[ncol]--;                 /* back up over the peeked char */
            if (colp[ncol] < buffer)
                colp[ncol] = &buffer[BUFS];
        }
        ...
```

Because `colp[ncol]--` never writes back, the first character of every file is lost:
`printf 'prline\n' | pr -t` prints `rline`. Confirmed on nd100x under the ND-100 BSD kernel.

## Minimal reproducer -- FAILS (store dropped)

`prbug3.c`, compiled `nd100-nd-bsd-ccom -xuchar`:

```c
#define BUFS 9000
char buffer[BUFS];
char *colp[72];
int ncol, mflg, nofile;

main()
{
	colp[ncol] = buffer;
	while (mflg&&nofile || (!mflg)&&tpgetc(ncol)>0) {
		if (mflg==0) {
			colp[ncol]--;
			if (colp[ncol] < buffer)
				colp[ncol] = &buffer[BUFS];
		}
		putpage();
	}
	return (0);
}
```

Emitted code for the `colp[ncol]--; if (colp[ncol] < buffer)` region:

```
	jpl i [.word cptr_sub ]      # colp[ncol] - 1
	stt ,b -20                   # result -> scratch slot ...
	stx ,b -19                   #   ... which is never read again (DEAD)
	ldt [.word _buffer]          # if (colp[ncol] < buffer):
	rclr dx
	stt ,b -10
	stx ,b -9
	lda [.word _colp]            # &colp[ncol]
	ldt i [.word _ncol]
	sht zin 01
	radd st da
	copy sa dx
	ldt ,x 0                     # RE-READ colp[ncol] FROM MEMORY (stale, un-decremented)
	ldx ,x 1
	stt ,b -12
	stx ,b -11
	...compare colp[ncol](memory) with buffer...
```

There is no `stt ,x 0 / sta ,x 1` (array-element store) for the decrement between the
`cptr_sub` call and the `if`. The only element store-back in the whole block belongs to
the conditional `colp[ncol] = &buffer[BUFS]` branch.

## Contrast -- these variants COMPILE CORRECTLY (store emitted)

Remove the loop (or the call in the loop condition) and ccom emits the write-back
(`cptr_sub` result -> `stt ,x 0 / sta ,x 1` back to the element):

`prbug2.c` -- CORRECT:

```c
char buf[8];
char *cp[4];
int n;
main() {
	n = 0;
	cp[n] = buf;
	cp[n]--;
	if (cp[n] < buf)
		cp[n] = &buf[8];
	return (0);
}
```

Trigger, precisely: in-place `p[i]--` on a `char *[]` element, global index, inside a
loop whose condition contains a call.

## Port-side workaround now in use (so the port is unblocked)

`usr/src/bin/nd100/patches/manual/pr.c.diff` forces the write-back with an explicit
local temp (assignment forms store back reliably):

```c
	register char *cbp;
	...
		if (mflg==0) {
			cbp = colp[ncol];
			cbp--;
			if (cbp < buffer)
				cbp = &buffer[BUFS];
			colp[ncol] = cbp;
		}
```

ccom then emits the store-back and pr prints `prline`. The workaround is only in the
port; the compiler bug is unfixed.

## Expected fix

The post-in/decrement of a `char *[]` element must store its computed value back to the
element (the lvalue side effect), independent of whether the result is also consumed by a
following expression, and the following read must observe the updated value -- in loop
context as well as straight-line.

## Requested regression test (verified against current ccom)

Please add a run-level regression test to `tests/nd100/`. The following case is
self-contained (no libc), mirrors the failing pattern, and is observable purely via
exit code. **Verified now:** current ccom builds it and it exits **4** (the dropped
store), while the correct exit code is **3** -- so it fails today and will pass once
the store-back is emitted.

`tests/nd100/NNN_charptr_array_postdec.c` (with an empty `NNN_charptr_array_postdec.preprocess`
marker, and `NNN_charptr_array_postdec.rc` containing `3`):

```c
/* Bug #128: in-place post-decrement of a char*[] element (global int index)
 * inside a loop whose condition contains a call must store the decremented
 * pointer back to the element. */
char buf[8];
char *cp[4];
int idx;
int calls;

feed()
{
	return (calls++ == 0);		/* true once -> loop body runs exactly once */
}

main()
{
	idx = 0;
	cp[idx] = &buf[4];
	while (feed()) {
		cp[idx]--;			/* must become &buf[3] */
		if (cp[idx] < buf)
			cp[idx] = &buf[7];
	}
	return (cp[idx] - buf);		/* 3 if stored back, 4 if dropped */
}
```

Verified with:

```
sh run_tests.sh --level=run --no-compare NNN_charptr_array_postdec
# current ccom:  FAIL  (exit code 4, expected 3)
# after fix:     PASS  (exit code 3)
```

The `.expected` assembly assertion, if you want one, should show a
`stt ,x 0 / sta ,x 1` store-back to the `cp[idx]` element immediately after the
`cptr_sub` call (it is absent today).
