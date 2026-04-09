/* Bug #107 Layer 1 documentation + workaround verification.
 *
 * Userland team's diagnostic: when a K&R-defined function declares
 * `char *` as a parameter and the caller passes a non-char pointer
 * (e.g. int *, struct *), the caller pushes 1 word (its expression
 * type) but the callee reads 2 words (char* on nd100).  Subsequent
 * args read from the wrong slots.  This is the Bug #107 Layer 1
 * issue inside libc qsort(char *base, ...) which made every cmp
 * callback unreachable.
 *
 * PCC follows K&R rules correctly here -- without prototypes, the
 * caller pushes args using the expression types.  The fix is to
 * either:
 *   (a) declare the callee with non-char pointer (preferred), or
 *   (b) cast at the call site, or
 *   (c) use ANSI prototypes.
 *
 * This test verifies that the (a) workaround actually works on
 * nd100: qsort-style wrapper takes int* and casts internally.
 */

static int saw_marker;
static int saw_cb;

int my_cb(p) char *p; { return p[0]; }

/* Workaround (a): declare base as `int *' to match the most-common
 * caller usage.  Internal char* arithmetic uses an explicit cast. */
int target(ibase, marker, cb) int *ibase; int marker; int (*cb)(); {
  char *base = (char *)ibase;
  if (marker == 0x4afe) saw_marker = 1;
  if (cb == my_cb) saw_cb = 1;
  return base[0];
}

main() {
  static int x;
  saw_marker = 0;
  saw_cb = 0;
  x = 'A';   /* low byte */
  target(&x, 0x4afe, my_cb);
  if (saw_marker != 1) return 1;
  if (saw_cb != 1) return 2;
  return 0;
}
