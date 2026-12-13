/* Bug #066 regression: getc macro pattern must use cptr_add,
 * not rinc dx, for ptr++ on struct member through register pointer.
 * Tests 4+ sequential reads to catch unnormalized byte offsets.
 */
struct iob { int cnt; char *ptr; };

int nd_getc(p)
register struct iob *p;
{
	return (--(p)->cnt >= 0 ? (int)(*(p)->ptr++) : -1);
}

main()
{
	char buf[10];
	struct iob f;
	int c;
	int i;
	int ok;

	buf[0] = 72;
	buf[1] = 101;
	buf[2] = 108;
	buf[3] = 108;
	buf[4] = 111;

	f.ptr = buf;
	f.cnt = 5;

	ok = 1;
	c = nd_getc(&f);
	if (c != 72) return 1;
	c = nd_getc(&f);
	if (c != 101) return 2;
	c = nd_getc(&f);
	if (c != 108) return 3;
	c = nd_getc(&f);
	if (c != 108) return 4;
	c = nd_getc(&f);
	if (c != 111) return 5;
	c = nd_getc(&f);
	if (c != -1) return 6;
	return 0;
}
