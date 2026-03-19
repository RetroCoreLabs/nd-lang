/* Bug 046: char-returning function in if + char*->struct* assign.
 * PCC crashed with "Cannot generate code, op =" because there was
 * no ASSIGN SAREG TUCHAR, SAREG TUCHAR template (reg->reg for char).
 */
struct foo { int a; int b; };

char chkid();
char *malloc();
int length();

char chkid(p) char *p; { return (*p != 0); }

struct foo *test(p)
	char *p;
{
	struct foo *nscan;
	if (chkid(p)) {
		nscan = malloc(length(p));
		return(nscan);
	}
	return(0);
}

main()
{
	struct foo *r;
	r = test("hello");
	if (r == 0) return 1;
	r = test("");
	if (r != 0) return 2;
	return 0;
}

int length(s) char *s; { int n; n = 0; while (s[n]) n++; return n + 1; }
char *malloc(n) int n; { static int buf[100]; static int p; char *r; r = (char *)&buf[p]; p = p + n; return r; }
