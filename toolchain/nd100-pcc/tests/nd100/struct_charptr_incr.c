struct buf { int cnt; char *ptr; };

putch(c, bp)
int c;
struct buf *bp;
{
	*(bp->ptr++) = c;
}

int main()
{
	struct buf b;
	char data[4];

	data[0] = 0;
	data[1] = 0;
	b.cnt = 0;
	b.ptr = data;

	putch(42, &b);
	return data[0];
}
