double gd;
int is_int(d) double d; {
  if ((long)d == d) return 1;
  return 0;
}
main() {
  gd = 5.0;
  if (is_int(gd) != 1) return 1;
  gd = 5.5;
  if (is_int(gd) != 0) return 2;
  return 0;
}
