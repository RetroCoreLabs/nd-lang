/*
 * Many arguments in a single call, mixing 1-word (int) and 2-word
 * (long / char*) values, so the per-argument slot offsets must be
 * computed correctly (a wrong width shifts every later argument).
 * Also stresses maxargsz (the reserved outgoing-argument area).
 * Returns 0 on success, else the first failing check number.
 */

char buf[16];

int
mix(i1, l1, cp, i2, l2, i3)
int i1;
long l1;
char *cp;
int i2;
long l2;
int i3;
{
	if (i1 != 11) return 1;
	if (l1 != 100000L) return 2;
	if (*cp != 50) return 3;	/* buf[5] = 50 */
	if (i2 != 22) return 4;
	if (l2 != 200000L) return 5;
	if (i3 != 33) return 6;
	return 0;
}

int
allwide(a, b, c, d)
long a;
long b;
long c;
long d;
{
	if (a != 1L) return 10;
	if (b != 2L) return 11;
	if (c != 3L) return 12;
	if (d != 4L) return 13;
	if (a + b + c + d != 10L) return 14;
	return 0;
}

main()
{
	int rc;
	int i;

	for (i = 0; i < 16; i++)
		buf[i] = i * 10;
	rc = mix(11, 100000L, buf + 5, 22, 200000L, 33);
	if (rc != 0)
		return rc;
	return allwide(1L, 2L, 3L, 4L);
}
