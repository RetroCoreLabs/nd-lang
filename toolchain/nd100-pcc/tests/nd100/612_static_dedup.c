/* Verify static char[] in same function don't alias.
 * This is the pattern used by libc asctime(). */
char *get_a() {
  static char wday[3];
  static char mon[3];
  static char res[8];
  wday[0]='M'; wday[1]='o'; wday[2]='n';
  mon[0]='J'; mon[1]='a'; mon[2]='n';
  res[0]=wday[0]; res[1]=mon[0]; res[2]=' ';
  res[3]=wday[1]; res[4]=mon[1]; res[5]=' ';
  res[6]=wday[2]; res[7]=mon[2];
  return res;
}
main() {
  char *p = get_a();
  if (p[0] != 'M') return 1;
  if (p[1] != 'J') return 2;
  if (p[2] != ' ') return 3;
  if (p[3] != 'o') return 4;
  if (p[4] != 'a') return 5;
  if (p[6] != 'n') return 6;
  if (p[7] != 'n') return 7;
  return 0;
}
