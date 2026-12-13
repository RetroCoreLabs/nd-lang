/* More variants for Bug #105 follow-up coverage. */
#define BIG int big[100];

/* T1: long load/store with far locals */
long g_l = 0x12345678L;
int t1() {
  BIG
  long l1, l2;
  l1 = g_l;
  l2 = l1;
  if (l1 != g_l) return 1;
  if (l2 != l1) return 2;
  return 0;
}

/* T2: long arithmetic */
int t2() {
  BIG
  long a, b, c;
  a = 1000000L;
  b = 500000L;
  c = a + b;
  if (c != 1500000L) return 1;
  c = a - b;
  if (c != 500000L) return 2;
  return 0;
}

/* T3: long compound assignment */
int t3() {
  BIG
  long l;
  l = 100L;
  l += 200L;
  l -= 50L;
  if (l != 250L) return 1;
  return 0;
}

/* T4: struct copy ZP-style: local = global with far local destination */
struct s8 { int v[8]; };
struct s8 g_s8 = { 1, 2, 3, 4, 5, 6, 7, 8 };
int t4() {
  BIG
  struct s8 lcl;
  lcl = g_s8;
  if (lcl.v[0] != 1) return 1;
  if (lcl.v[7] != 8) return 2;
  return 0;
}

/* T5: pass struct by value where source is far local */
int sum8(s) struct s8 s; {
  return s.v[0] + s.v[1] + s.v[2] + s.v[3] +
         s.v[4] + s.v[5] + s.v[6] + s.v[7];
}
int t5() {
  BIG
  struct s8 lcl;
  lcl.v[0]=1; lcl.v[1]=2; lcl.v[2]=3; lcl.v[3]=4;
  lcl.v[4]=5; lcl.v[5]=6; lcl.v[6]=7; lcl.v[7]=8;
  if (sum8(lcl) != 36) return 1;
  return 0;
}

/* T6: deeply-nested struct copy */
struct nested { struct s8 inner; int trailer; };
int t6() {
  BIG
  struct nested a, b;
  a.inner.v[0] = 99;
  a.inner.v[7] = 77;
  a.trailer = 42;
  b = a;
  if (b.inner.v[0] != 99) return 1;
  if (b.inner.v[7] != 77) return 2;
  if (b.trailer != 42) return 3;
  return 0;
}

/* T7: function pointer call with multi-arg */
int g_helper(a, b, c) int a, b, c; { return a*100 + b*10 + c; }
int t7() {
  BIG
  int (*fp)();
  fp = g_helper;
  if ((*fp)(1, 2, 3) != 123) return 1;
  return 0;
}

/* T8: struct array indexing */
struct kvp { int key; int val; };
int t8() {
  BIG
  struct kvp arr[5];
  int i;
  for (i = 0; i < 5; i++) {
    arr[i].key = i;
    arr[i].val = i * i;
  }
  if (arr[3].key != 3) return 1;
  if (arr[4].val != 16) return 2;
  return 0;
}

/* T9: pointer to function returning struct via output param */
int set_kvp(p, k, v) struct kvp *p; int k, v; { p->key=k; p->val=v; return 0; }
int t9() {
  BIG
  struct kvp x;
  set_kvp(&x, 7, 49);
  if (x.key != 7) return 1;
  if (x.val != 49) return 2;
  return 0;
}

/* T10: chained struct copies through middle locals */
int t10() {
  BIG
  struct s8 a, b, c, d;
  int i;
  for (i = 0; i < 8; i++) a.v[i] = i + 1;
  b = a;
  c = b;
  d = c;
  if (d.v[0] != 1) return 1;
  if (d.v[7] != 8) return 2;
  return 0;
}

/* T11: struct copy via pointer where dest is far local, src is global */
int t11() {
  BIG
  struct s8 lcl;
  struct s8 *p = &lcl;
  *p = g_s8;
  if (lcl.v[0] != 1) return 1;
  if (lcl.v[7] != 8) return 2;
  return 0;
}

/* T12: struct copy via pointer where src is far local, dest is global */
int t12() {
  BIG
  struct s8 lcl;
  struct s8 *p = &lcl;
  int i;
  for (i = 0; i < 8; i++) lcl.v[i] = 100 + i;
  g_s8 = *p;
  if (g_s8.v[0] != 100) return 1;
  if (g_s8.v[7] != 107) return 2;
  return 0;
}

/* T13: nested function call with intermediate temp */
int multby(a, b) int a, b; { return a * b; }
int t13() {
  BIG
  int x;
  x = multby(multby(2, 3), multby(4, 5));
  if (x != 120) return 1;
  return 0;
}

/* T14: return value passed through several functions */
int double_it(x) int x; { return x * 2; }
int triple_it(x) int x; { return x * 3; }
int t14() {
  BIG
  int x;
  x = double_it(triple_it(7));
  if (x != 42) return 1;
  return 0;
}

/* T15: char array used after a function call */
int t15() {
  BIG
  char buf[16];
  int i;
  for (i = 0; i < 16; i++) buf[i] = 'A' + i;
  g_helper(1, 2, 3);
  for (i = 0; i < 16; i++) {
    if (buf[i] != 'A' + i) return i + 1;
  }
  return 0;
}

main()
{
  if (t1() != 0) return 1;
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
  return 0;
}
