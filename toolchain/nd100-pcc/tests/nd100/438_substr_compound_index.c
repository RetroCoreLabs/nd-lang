/* Bug 045: COLORMAP with compound charptr index s[n+m-1].
 * Pattern from awk/run.c substr(): single charptr s with
 * compound index expression n+m-1 (2 variable leaves).
 * classb_reduce L1 must extract the compound index.
 */
char gbuf[20];
int result;

int getlen(s) char *s; { return 5; }
char *getval(p) int *p; { return gbuf; }
void usestr(s) char *s; { result = 1; }

substr(a)
int **a;
{
	char *s, temp;
	int k, m, n;
	s = getval(a[0]);
	k = getlen(s) + 1;
	m = 1;
	n = k - m;
	temp = s[n+m-1];
	s[n+m-1] = 0;
	usestr(s + m - 1);
	s[n+m-1] = temp;
	return 0;
}

main()
{
	int *dummy;
	char *p;
	p = gbuf;
	p[0] = 65; p[1] = 66; p[2] = 67;
	p[3] = 68; p[4] = 69; p[5] = 0;
	result = 0;
	substr(&dummy);
	if (result != 1) return 1;
	return 0;
}
