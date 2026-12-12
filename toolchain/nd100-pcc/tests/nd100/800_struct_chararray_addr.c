struct fileblk {
	int fdes;
	unsigned flin;
	char feof;
	char fsiz;
	char *fnxt;
	char *fend;
	char **feval;
	struct fileblk *fstak;
	char fbuf[64];
};

struct fileblk standin_blk;

test()
{
	struct fileblk *f;
	char *p, *q;

	f = &standin_blk;
	f->fnxt = f->fend = f->fbuf;
	if (f->fnxt != f->fend) return 1;
	if (f->fnxt != f->fbuf) return 2;

	p = f->fbuf;
	q = f->fbuf;
	if (p != q) return 3;
	if (p != f->fnxt) return 4;
	if (f->fnxt >= f->fend) return 0;
	return 5;
}

main()
{
	return test();
}
