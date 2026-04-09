/* Bug #107 second follow-up: classb_reduce L2 was extracting an
 * iteration variable (`min` in a for loop) to a TEMP that the
 * loop body's `min += qsz` updates never propagated to.  The loop
 * test always saw the original (or in this case uninitialized)
 * snapshot of `min`.  Userland team's qsort.c override hit this
 * for the bsort/byte-swap pattern with element size = 1 word. */

int cmp_int_at(p, q) char *p; char *q; {
  int *ip, *iq;
  ip = (int *)p;
  iq = (int *)q;
  return *ip - *iq;
}

bsort(base, n, qsz) char *base; int n; int qsz; {
  char c, *i, *j, *lo, *hi;
  char *min, *max;
  max = base + n * qsz;
  for (min = base; min < max - qsz; min += qsz) {
    for (j = min + qsz; j < max; j += qsz) {
      if (cmp_int_at(min, j) > 0) {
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
  static int arr[5];
  arr[0] = 5; arr[1] = 3; arr[2] = 1; arr[3] = 4; arr[4] = 2;
  bsort((char *)arr, 5, 2);
  if (arr[0] != 1) return 1;
  if (arr[1] != 2) return 2;
  if (arr[2] != 3) return 3;
  if (arr[3] != 4) return 4;
  if (arr[4] != 5) return 5;
  return 0;
}
