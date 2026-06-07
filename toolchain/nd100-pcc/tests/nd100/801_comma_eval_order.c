struct blk {
	char *fnxt;
	char *fend;
	char fbuf[8];
};

struct blk b1, b2;
struct blk *standin;

test()
{
	struct blk *f;

	b1.fnxt = b1.fbuf;
	b1.fend = b1.fbuf + 5;

	b2.fnxt = b2.fbuf;
	b2.fend = b2.fbuf;

	standin = &b2;
	f = &b1;
	if ((f = standin, f->fnxt != f->fend))
		return 1;
	return 0;
}

main()
{
	return test();
}
