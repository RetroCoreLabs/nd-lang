char tab[7][3] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
int callee(args) int *args; {
  char *s = *(char **)args;
  return s[0];
}
main() {
  int va[2];
  *(char **)va = tab[1];
  return callee(va);
}
