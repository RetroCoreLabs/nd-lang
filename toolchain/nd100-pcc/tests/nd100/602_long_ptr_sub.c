struct s { int pad[22]; };
long pl(p) struct s *p; { return (long)p; }
main() {
  struct s arr[3];
  long a, b;
  a = pl(&arr[0]);
  b = pl(&arr[1]);
  if (b - a == 0L) return 1;
  return 0;
}
