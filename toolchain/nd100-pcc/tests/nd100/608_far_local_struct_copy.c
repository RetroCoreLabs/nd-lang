struct di { int a, b, c, d, e, f; };
struct di src;
int test() {
  struct di buf[40];
  struct di *dp;
  dp = &buf[10];
  *dp = src;
  if (dp->a != src.a) return 1;
  if (dp->f != src.f) return 2;
  return 0;
}
main()
{
  src.a = 11; src.b = 22; src.c = 33;
  src.d = 44; src.e = 55; src.f = 66;
  return test();
}
