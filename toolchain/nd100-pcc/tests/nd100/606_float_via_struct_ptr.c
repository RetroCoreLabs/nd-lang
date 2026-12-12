struct val { double fval; int tag; };
int is_int(vp) struct val *vp; {
  if ((long)vp->fval == vp->fval) return 1;
  return 0;
}
int store_double(vp) struct val *vp; {
  long l;
  l = (long)vp->fval;
  if (l != 5) return 1;
  return 0;
}
main()
{
  struct val v;
  v.fval = 5.0;
  v.tag = 0;
  if (store_double(&v) != 0) return 1;
  if (is_int(&v) != 1) return 2;
  v.fval = 5.5;
  if (is_int(&v) != 0) return 3;
  return 0;
}
