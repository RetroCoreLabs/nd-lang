struct s { int a; int b; int c; };
void copy_struct(to, from) struct s *to, *from; { *to = *from; }
main()
{
  struct s x, y;
  x.a = 11; x.b = 22; x.c = 33;
  y.a = 0; y.b = 0; y.c = 0;
  copy_struct(&y, &x);
  if (y.a != 11) return 1;
  if (y.b != 22) return 2;
  if (y.c != 33) return 3;
  if (x.a != 11) return 4;
  return 0;
}
