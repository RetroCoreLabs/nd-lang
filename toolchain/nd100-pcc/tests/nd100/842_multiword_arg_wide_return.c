/*
 * Multi-word arguments combined with multi-word RETURN values: a
 * char*-returning function called with two char* arguments (the exact
 * combine(a,b) shape from the field report), a struct-returning function
 * (hidden return-pointer argument shifts every real argument by one
 * word), and a struct passed BY VALUE that contains multi-word fields.
 * Returns 0 on success, else the first failing check number.
 */

char buf[16];

struct box {
	long v;
	char *p;
};

char *
pick_hi(a, b)
char *a;
char *b;
{
	return (a > b) ? a : b;
}

struct box
make_box(l, cp)
long l;
char *cp;
{
	struct box r;

	r.v = l + 1L;
	r.p = cp + 1;
	return r;
}

int
takes_box(b)
struct box b;
{
	if (b.v != 55555L) return 20;
	if (*b.p != 60) return 21;	/* buf[6] = 60 */
	return 0;
}

main()
{
	char *a, *b, *c;
	struct box bx;
	struct box arg;
	int rc;

	buf[4] = 44;
	buf[6] = 60;
	buf[8] = 88;
	a = buf + 4;
	b = buf + 8;

	/* char*-returning function with two char* args. */
	c = pick_hi(a, b);
	if (c != b) return 1;
	if (*c != 88) return 2;
	c = pick_hi(b, a);
	if (c != b) return 3;

	/* struct-returning function with a long + char* arg. */
	bx = make_box(1000L, buf + 5);
	if (bx.v != 1001L) return 4;
	if (*bx.p != 60) return 5;	/* buf[6] = 60 */

	/* struct-by-value argument carrying multi-word fields. */
	arg.v = 55555L;
	arg.p = buf + 6;
	rc = takes_box(arg);
	if (rc != 0) return rc;

	return 0;
}
