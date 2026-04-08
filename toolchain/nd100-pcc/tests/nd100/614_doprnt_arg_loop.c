/* Lock in correct codegen for the doprnt-style argp read loop:
 * caller passes char* via FUNARG, callee uses *(char **)argp to
 * recover and advances argp += 2.  Verifies the literal-passing
 * + cast-read pattern actually used by libc vfprintf/doprnt. */
char wday[7][3] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
char mon[12][3] = {"Jan","Feb","Mar","Apr","May","Jun",
                   "Jul","Aug","Sep","Oct","Nov","Dec"};

/* Print N char* args via the doprnt-style int* + cast pattern.
 * "Print" here means accumulating their first byte into a sum. */
int sum_first_bytes(args, n) int *args; int n; {
  int i, sum;
  char *s;
  sum = 0;
  for (i = 0; i < n; i++) {
    s = *(char **)args;
    sum = sum + s[0];
    args = args + 2;
  }
  return sum;
}

/* Variadic-style caller: a fixed-arg function that builds a stack
 * area of char* slots and passes &slots to the loop helper. */
int wrap3(a, b, c) char *a; char *b; char *c; {
  /* `args' parameter is a 1-word int*, but we pretend the args
   * are stored as 3 contiguous char* pairs starting at &a.  This
   * matches PCC's stack layout for K&R varargs: caller stores
   * char* args at consecutive offsets, callee reads via int*. */
  return sum_first_bytes(&a, 3);
}

main()
{
  /* "Mon" + "Apr" + "Wed" = 'M' + 'A' + 'W' = 77 + 65 + 87 = 229 */
  if (wrap3(wday[1], mon[3], wday[3]) != 229) return 1;
  /* "Sun" + "Jan" + "Sat" = 'S' + 'J' + 'S' = 83 + 74 + 83 = 240 */
  if (wrap3(wday[0], mon[0], wday[6]) != 240) return 2;
  /* "Tue" + "Dec" + "Fri" = 'T' + 'D' + 'F' = 84 + 68 + 70 = 222 */
  if (wrap3(wday[2], mon[11], wday[5]) != 222) return 3;
  return 0;
}
