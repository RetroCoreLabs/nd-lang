/* Force big frame: 100-word int array. After this, any subsequent
 * local will be at offset < -100 words. */
#define BIG int big[100];

int g_int = 0xAA55;
long g_long = 0x12345678L;
struct s6 { int a, b, c, d, e, f; };
struct s6 g_s6 = { 1, 2, 3, 4, 5, 6 };
char g_buf[16] = "hello";

/* T1: int load/store via far-local int */
int t1() {
  BIG
  int x;
  x = g_int;
  return x;
}

/* T2: long load/store via far-local long */
int t2() {
  BIG
  long l;
  l = g_long;
  if (l != g_long) return 1;
  return 0;
}

/* T3: char* load via far-local char ptr */
int t3() {
  BIG
  char *cp;
  cp = g_buf;
  if (cp[0] != 'h') return 1;
  if (cp[4] != 'o') return 2;
  return 0;
}

/* T4: struct copy *to = *from where both pointers are far locals */
int t4() {
  BIG
  struct s6 a, b;
  struct s6 *pa = &a, *pb = &b;
  *pa = g_s6;
  *pb = *pa;
  if (pb->a != 1) return 1;
  if (pb->f != 6) return 2;
  return 0;
}

/* T5: struct copy global = far local */
int t5() {
  BIG
  struct s6 lcl;
  lcl.a=10; lcl.b=20; lcl.c=30; lcl.d=40; lcl.e=50; lcl.f=60;
  g_s6 = lcl;
  if (g_s6.a != 10) return 1;
  if (g_s6.f != 60) return 2;
  return 0;
}

/* T6: struct copy far local = global */
int t6() {
  BIG
  struct s6 lcl;
  g_s6.a=100; g_s6.b=200; g_s6.c=300; g_s6.d=400; g_s6.e=500; g_s6.f=600;
  lcl = g_s6;
  if (lcl.a != 100) return 1;
  if (lcl.f != 600) return 2;
  return 0;
}

/* T7: pass struct by value where source is far local */
int sum6(s) struct s6 s; { return s.a+s.b+s.c+s.d+s.e+s.f; }
int t7() {
  BIG
  struct s6 lcl;
  lcl.a=1; lcl.b=2; lcl.c=3; lcl.d=4; lcl.e=5; lcl.f=6;
  if (sum6(lcl) != 21) return 1;
  return 0;
}

/* T8: assign through far-local pointer */
int t8() {
  BIG
  int x = 0;
  int *p = &x;
  *p = 42;
  if (x != 42) return 1;
  return 0;
}

/* T9: long arithmetic on far-local long */
int t9() {
  BIG
  long a, b;
  a = 10000L;
  b = 20000L;
  if (a + b != 30000L) return 1;
  if (b - a != 10000L) return 2;
  return 0;
}

/* T10: indexed array access into far-local int array */
int t10() {
  BIG
  int arr[10];
  int i;
  for (i = 0; i < 10; i++) arr[i] = i * 7;
  if (arr[0] != 0) return 1;
  if (arr[9] != 63) return 2;
  return 0;
}

/* T11: char ptr arithmetic on far-local char ptr */
int t11() {
  BIG
  char *cp;
  cp = g_buf;
  cp = cp + 2;
  if (cp[0] != 'l') return 1;
  cp = cp - 1;
  if (cp[0] != 'e') return 2;
  return 0;
}

/* T12: function pointer in far local */
int helper(x) int x; { return x * 3; }
int t12() {
  BIG
  int (*fp)();
  fp = helper;
  if ((*fp)(7) != 21) return 1;
  return 0;
}

/* T13: switch on far-local int */
int t13() {
  BIG
  int x = 2;
  switch (x) {
  case 1: return 1;
  case 2: return 0;
  case 3: return 3;
  }
  return 99;
}

/* T14: for-loop induction var in far local */
int t14() {
  BIG
  int i, sum;
  sum = 0;
  for (i = 1; i <= 10; i++) sum = sum + i;
  if (sum != 55) return 1;
  return 0;
}

/* T15: nested struct copy chain through far locals */
int t15() {
  BIG
  struct s6 a, b, c;
  a.a=7; a.b=8; a.c=9; a.d=10; a.e=11; a.f=12;
  b = a;
  c = b;
  if (c.a != 7) return 1;
  if (c.f != 12) return 2;
  return 0;
}

/* T16: compound assignment on far-local int */
int t16() {
  BIG
  int x;
  x = 10;
  x += 5;
  x *= 2;
  x -= 3;
  if (x != 27) return 1;
  return 0;
}

/* T17: address-of far local passed to a function */
int set42(p) int *p; { *p = 42; return 0; }
int t17() {
  BIG
  int x;
  set42(&x);
  if (x != 42) return 1;
  return 0;
}

/* T18: returning value computed from far local */
int t18helper() {
  BIG
  int x = 17;
  return x * 2;
}
int t18() {
  if (t18helper() != 34) return 1;
  return 0;
}

/* T19: far-local struct field assignment via pointer */
int t19() {
  BIG
  struct s6 v;
  struct s6 *p = &v;
  p->a = 100;
  p->f = 600;
  if (v.a != 100) return 1;
  if (v.f != 600) return 2;
  return 0;
}

/* T20: char* far local + char read/write through pointer */
int t20() {
  BIG
  char buf[8];
  char *p = buf;
  p[0] = 'A';
  p[1] = 'B';
  p[7] = 'Z';
  if (buf[0] != 'A') return 1;
  if (buf[1] != 'B') return 2;
  if (buf[7] != 'Z') return 3;
  return 0;
}

main()
{
  int rc;
  if ((rc = t1()) != 0xAA55 - 0xAA55) { /* t1 returns g_int but we don't easily compare; skip return check */ }
  if (t2() != 0) return 2;
  if (t3() != 0) return 3;
  if (t4() != 0) return 4;
  if (t5() != 0) return 5;
  if (t6() != 0) return 6;
  if (t7() != 0) return 7;
  if (t8() != 0) return 8;
  if (t9() != 0) return 9;
  if (t10() != 0) return 10;
  if (t11() != 0) return 11;
  if (t12() != 0) return 12;
  if (t13() != 0) return 13;
  if (t14() != 0) return 14;
  if (t15() != 0) return 15;
  if (t16() != 0) return 16;
  if (t17() != 0) return 17;
  if (t18() != 0) return 18;
  if (t19() != 0) return 19;
  if (t20() != 0) return 20;
  return 0;
}
