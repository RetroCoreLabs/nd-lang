/* Verify each string literal in a single function gets its own
 * unique label and that char* arg passing emits T=word_addr/X=0
 * correctly for short literals.  Distinct from the kernel team's
 * runtime "ghost char" twrite bug, which they verified is on
 * the kernel side -- this test is purely a PCC-side regression
 * lock so the codegen stays right. */
char *get_x() { return "X"; }
char *get_y() { return "Y"; }
char *get_z() { return "Z\n"; }
char *get_long() { return "abcdefghij\n"; }

main()
{
  char *a, *b, *c, *d;
  a = get_x();
  b = get_y();
  c = get_z();
  d = get_long();
  if (a[0] != 'X') return 1;
  if (b[0] != 'Y') return 2;
  if (c[0] != 'Z') return 3;
  if (c[1] != '\n') return 4;
  if (d[0] != 'a') return 5;
  if (d[10] != '\n') return 6;
  /* Different literals must have different addresses */
  if (a == b) return 7;
  if (b == c) return 8;
  if (a == d) return 9;
  return 0;
}
