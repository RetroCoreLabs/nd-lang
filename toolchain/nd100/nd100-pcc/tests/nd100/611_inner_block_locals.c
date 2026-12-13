/* Two same-named char arrays in different inner blocks of the
 * same function -- kernel team's claim that Bug #105 promotion
 * causes them to alias.  They are 4 bytes each, well below the
 * promotion threshold (100 words), so they should NOT be
 * promoted and should each get their own (or shared, since
 * non-overlapping lifetimes) stack slot. */
int g_buf[2];
int idx = 0;
int wr(c) int c; { g_buf[idx++] = c; return 0; }
void print_fd(fd, n) int fd, n; {
    { char nb[4]; nb[0]='A'; wr(nb[0]); }
    { char nb[4]; nb[0]='B'; wr(nb[0]); }
}
main()
{
  print_fd(0, 0);
  if (g_buf[0] != 'A') return 1;
  if (g_buf[1] != 'B') return 2;
  return 0;
}
