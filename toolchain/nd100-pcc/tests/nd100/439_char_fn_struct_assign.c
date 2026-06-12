/* Bug 046 variant: char-returning fn + struct member char* assign.
 * Tests the pattern from Bourne shell lookup(): valid() returns char,
 * then a typed allocation is assigned to a struct ptr, then a char*
 * is assigned to a struct char* member.
 *
 * Allocators are typed (struct namnod * and char *) so no char* ->
 * struct* cast is needed: that cast loses the byte-offset word and is
 * a hard error on ND-100.
 */
struct namnod {
	struct namnod *left;
	struct namnod *right;
	char *name;
	int flag;
};

char valid();
struct namnod *nalloc();
char *calloc();
char *copy();

char valid(s) char *s; { return (*s >= 'a' && *s <= 'z'); }

/* typed struct allocator (no cast) */
struct namnod *nalloc() {
	static struct namnod pool[20];
	static int p;
	struct namnod *r;
	r = &pool[p];
	p = p + 1;
	return r;
}

/* typed char buffer allocator (no cast) */
char *calloc(n) int n; {
	static char buf[200];
	static int p;
	char *r;
	r = &buf[p];
	p = p + n;
	return r;
}

char *copy(s) char *s; { char *d; d = calloc(10); d[0] = s[0]; d[1] = s[1]; d[2] = 0; return d; }

struct namnod *lookup(nam)
	char *nam;
{
	struct namnod *n;
	if (!valid(nam)) {
		return(0);
	}
	n = nalloc();
	n->name = copy(nam);
	n->left = 0;
	n->right = 0;
	n->flag = 1;
	return(n);
}

main()
{
	struct namnod *r;
	r = lookup("hi");
	if (r == 0) return 1;
	if (r->flag != 1) return 2;
	r = lookup("99");
	if (r != 0) return 3;
	return 0;
}
