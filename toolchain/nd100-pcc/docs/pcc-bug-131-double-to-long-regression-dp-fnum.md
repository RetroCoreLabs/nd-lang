# Bug #131 (REGRESSION from the #130 fix): new double->long expansion breaks libc `_dp_fnum` -- sort/ptx hang

To: nd100-pcc maintainer
From: ND-100 2.11BSD port (Ronny Hansen)
Re: #131 -- the new 32-bit `(long)double` / `(int)double` expansion (the fix for
    #130, currently UNCOMMITTED in the working tree: `arch/nd100/local2.c`,
    `arch/nd100/table.c`) miscompiles 2.11BSD libc's `_dp_fnum`.  Programs that
    printf through it hang in an infinite loop.

**#130 itself is genuinely fixed** -- `(long)` of a value above 32767 no longer
faults (`echo 500 600 | awk '{print $1*$2}'` prints 300000 instead of
"Floating exception").  This report is only about the regression it introduced.

## Impact

Two board programs regressed from GREEN to hanging: `sort` and `ptx`.  They
produce NO output at all and never terminate (>60 s; the harness reboots them).

## Proof it is the compiler (A/B, not inference)

libc was rebuilt twice, changing nothing but the compiler:

| libc compiled with                                   | sort | ptx |
|------------------------------------------------------|------|-----|
| ccom at `7eceab7` (pre-#130, built in a clean worktree) | ok   | ok  |
| ccom with the #130 fix (installed)                     | hang | hang|

Then narrowed to a SINGLE object: with the pre-#130 libc, rebuilding **only**
`stdio/doprnt.o` with the #130 ccom and relinking makes `sort` hang again.  So
the fault is in `doprnt.c` codegen, not anywhere else in libc.

## Where

`_dp_fnum()` in 2.11BSD `libc/stdio/doprnt.c` (the `%f` formatter).  It uses the
changed conversions, and the second one is inside a loop:

```c
whole = (long) d;                 /* doprnt.c:242 */
frac  = d - (double) whole;       /* :243        */
...
for (i = 0; i < prec; i++) {
        frac  = frac * 10.0;
        digit = (int) frac;       /* :279        */
        _dp_putc('0' + digit, iop);
        frac  = frac - (double) digit;   /* :283 */
}
```

Locals include `char buf[48]`, `double frac, round`, `long whole, q`,
`int i, n, neg, len, pad, digit`.

## Codegen diff (`__dp_fnum`, old -> new)

```
-	dnz -020
-	rclr da
-	bskp zro 070 dd
-	  radd cm1 cld ad1 sa da
+	stf ,b -117
+	bskp one 0170 dt
+	  jmp L428
+	bset bcm 0170 dt	# |d|
+L428:
+	stf ,b -114
+	dnz -040		# hi = |d| / 65536
+	sta ,b -111
+	nlz 020
+	fmu i [.word L432 ]
+	fad ,b -114
+	stf ,b -114
+	dnz -030		# mid = r / 256
+	sta ,b -110
+	nlz 020
+	fmu i [.word L434 ]
+	fad ,b -114
+	dnz -020		# lo
+	sta ,b -114
+	lda ,b -110
+	sha zin 010
+	add ,b -114
+	lda ,b -111
+	ldt ,b -117
+	bskp one 0170 dt
+	  jmp L430
+	radd cm1 cld ad1 sd dd
+	radd cm1 cld adc sa da
+L430:
```

The new sequence needs several scratch stack slots (`,b -117`, `-114`, `-111`,
`-110`).  The declared csav frame is unchanged in both builds (`.word 0164` =
116 words), and `-117` is the deepest slot in both, so the frame did not grow --
the new temporaries are placed INSIDE the existing frame.

Given the symptom is a non-terminating loop with no output, the most likely
cause is one of those scratch slots aliasing a live local of `_dp_fnum` -- the
digit-loop counter `i`/`prec` or `frac` itself -- so the loop never advances.
I have not proven the exact collision; your allocator knowledge will pin it
faster than my black-box bisection.

## Reproduction

1. Build 2.11BSD libc `stdio/doprnt.c` with the #130 ccom, relink `sort`.
2. `echo bbb > /tmp/f_s; echo aaa >> /tmp/f_s; sort /tmp/f_s` -> hangs, no output.
3. Rebuild only that object with a pre-#130 ccom -> passes (prints `aaa`, `bbb`).

A synthetic function mirroring `_dp_fnum`'s shape (48-byte local array +
`(long)d` + `(int)frac` inside a counted loop) did NOT reproduce a codegen
difference for me, so the trigger appears to depend on `_dp_fnum`'s actual
register/slot pressure rather than the statement shape alone.

## Note

Filed as a compiler bug; the port does not patch pcc.  The port tree is
currently built with the #130 ccom, so `sort` and `ptx` sit RED until this is
resolved.  Everything else on the 120-program board is unaffected.
