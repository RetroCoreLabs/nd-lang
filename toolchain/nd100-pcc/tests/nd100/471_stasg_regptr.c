struct afile {
	int ftype;
	int fnum;
	int fmode;
	int fnl;
};

static struct afile zero;

gstat(fp)
register struct afile *fp;
{
	*fp = zero;
	return fp->ftype;
}

main()
{
	struct afile x;
	x.ftype = 99;
	x.fnum = 88;
	x.fmode = 77;
	x.fnl = 66;
	gstat(&x);
	if (x.ftype != 0) return 1;
	if (x.fnum != 0) return 2;
	if (x.fmode != 0) return 3;
	if (x.fnl != 0) return 4;
	return 0;
}
