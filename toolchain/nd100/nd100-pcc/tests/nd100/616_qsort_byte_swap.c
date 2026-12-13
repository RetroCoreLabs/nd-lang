/* qsort.c byte-swap loop, replicated exactly. */
char buf[80];

int
swapn(a, b, sz) char *a; char *b; int sz; {
  char c, *i, *j, *hi;
  for (i = a, j = b, hi = a + sz; i < hi; ) {
    c = *j;
    *j++ = *i;
    *i++ = c;
  }
  return 0;
}

main()
{
  int k;
  /* Two 6-char buffers within buf (offset 0..5 and 6..11). */
  for (k = 0; k < 6; k++) buf[k] = '0' + k;
  for (k = 6; k < 12; k++) buf[k] = 'A' + (k - 6);
  swapn(buf, buf + 6, 6);
  /* Now: buf[0..5] = "ABCDEF", buf[6..11] = "012345" */
  for (k = 0; k < 6; k++) {
    if (buf[k] != 'A' + k) return 1 + k;
    if (buf[k + 6] != '0' + k) return 100 + k;
  }
  return 0;
}
