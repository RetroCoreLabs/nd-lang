/* Bug #107 second follow-up: classb_reduce L2 was extracting an
 * iteration variable (`min` in a for loop) to a TEMP that the
 * loop body's `min += qsz` updates never propagated to.  The loop
 * test always saw the original (or uninitialized) snapshot of `min`.
 *
 * The original reproducer compared elements as ints via a char* ->
 * int* cast in the callback; that cast loses the byte-offset word and
 * is a hard error on ND-100.  This version sorts char elements and
 * compares them directly, so the nested char* iteration (min, j, i,
 * lo, hi) -- the actual trigger for the bug -- is preserved without
 * any char* -> non-char* cast.
 */

/* returns int: a comparator must preserve the sign of the difference.
 * (char return would truncate a negative *p-*q to an unsigned byte.) */
int cmp_at(p, q) char *p; char *q; { return *p - *q; }

bsort(base, n, qsz) char *base; int n; int qsz; {
  char c, *i, *j, *lo, *hi;
  char *min, *max;
  max = base + n * qsz;
  for (min = base; min < max - qsz; min += qsz) {
    for (j = min + qsz; j < max; j += qsz) {
      if (cmp_at(min, j) > 0) {
        for (i = min, lo = j, hi = min + qsz; i < hi; ) {
          c = *lo;
          *lo++ = *i;
          *i++ = c;
        }
      }
    }
  }
  return 0;
}

main() {
  static char arr[5];
  arr[0] = 5; arr[1] = 3; arr[2] = 1; arr[3] = 4; arr[4] = 2;
  bsort(arr, 5, 1);
  if (arr[0] != 1) return 1;
  if (arr[1] != 2) return 2;
  if (arr[2] != 3) return 3;
  if (arr[3] != 4) return 4;
  if (arr[4] != 5) return 5;
  return 0;
}
