int test();
main() {
  char buf[256];
  int i;
  for (i = 0; i < 256; i++) buf[i] = 0;
  buf[0] = 'X';
  buf[8] = 'Y';
  buf[15] = 'Z';
  test();
  if (buf[0] != 'X') return 1;
  if (buf[8] != 'Y') return 2;
  if (buf[15] != 'Z') return 3;
  return 0;
}
test() { return 0; }
