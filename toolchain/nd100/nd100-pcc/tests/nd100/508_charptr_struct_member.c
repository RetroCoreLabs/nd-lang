struct buf {
	int tag;
	char *bp;
};

int data[3];

int
read_via_struct(sp)
struct buf *sp;
{
	return *sp->bp;
}

int
main()
{
	struct buf b;
	char *p;

	data[0] = 0x4142;
	data[1] = 0x4344;
	data[2] = 0x4546;

	p = (char *)data;
	b.tag = 99;
	b.bp = p;

	if (read_via_struct(&b) != 0x41) return 1;

	b.bp = p + 3;
	if (read_via_struct(&b) != 0x44) return 2;

	b.bp = p;
	b.bp = b.bp + 1;
	if (*b.bp != 0x42) return 3;

	b.bp = b.bp + 1;
	if (*b.bp != 0x43) return 4;

	if (b.tag != 99) return 5;

	return 21;
}
