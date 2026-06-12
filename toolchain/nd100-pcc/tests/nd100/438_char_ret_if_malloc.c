/* Bug 046: char-returning function in if + typed struct allocation.
 * PCC crashed with "Cannot generate code, op =" because there was
 * no ASSIGN SAREG TUCHAR, SAREG TUCHAR template (reg->reg for char).
 *
 * The trigger is a char-returning function (chkid) used in an if,
 * followed by a struct-pointer assignment.  The allocator returns
 * the correct type (struct foo *) so no char* -> struct* cast is
 * needed: such a cast loses the byte-offset word and is a hard
 * error on ND-100.
 */
struct foo { int a; int b; };

char chkid();
struct foo *getfoo();
int length();

char chkid(p) char *p; { return (*p != 0); }

struct foo *test(p)
	char *p;
{
	struct foo *nscan;
	if (chkid(p)) {
		nscan = getfoo(length(p));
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

/* typed bump allocator: returns struct foo * directly (no cast) */
struct foo *getfoo(n) int n; {
	static struct foo pool[20];
	static int p;
	struct foo *r;
	r = &pool[p];
	p = p + 1;
	return r;
}
