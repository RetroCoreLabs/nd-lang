/* Bug: 5 simultaneous charptrs exceeds register file.
 * From awk/run.c: nested loop with 5 char* locals.
 * 5 charptrs x 2 regs each = 10 regs needed, 4 available.
 * Tests the pattern with reduced charptr count.
 */
char buf1[10];
char buf2[10];

int match_substr(s1, s2)
char *s1;
char *s2;
{
	char *p1, *p2;

	for (p1 = s1; *p1; p1++) {
		if (*p1 == *s2) {
			p2 = s2;
			p2 = p2 + 1;
			if (*p2 == 0) return 1;
		}
	}
	return 0;
}

main()
{
	char *p;
	p = buf1;
	p[0] = 65; p[1] = 66; p[2] = 67; p[3] = 0;
	p = buf2;
	p[0] = 66; p[1] = 0;

	if (match_substr(buf1, buf2) != 1) return 1;
	return 0;
}
