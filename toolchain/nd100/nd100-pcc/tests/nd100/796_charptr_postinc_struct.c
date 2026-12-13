/* s->ptr++ = variable (struct member charptr postinc) */
struct iobuf {
	char *ptr;
	int count;
};

int buf[10];

fill(bp, c)
	struct iobuf *bp;
	int c;
{
	*bp->ptr++ = c;
	*bp->ptr++ = (c + 1);
	*bp->ptr++ = 65;
	bp->count = bp->count + 3;
}

main()
{
	struct iobuf b;
	b.ptr = (char *)buf;
	b.count = 0;
	fill(&b, 72);
	return b.count;
}
