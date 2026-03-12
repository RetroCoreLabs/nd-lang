/* All comparison ops with struct charptr + arith */
struct iob { int _cnt; char *_ptr; };

int tlt(sp, q) struct iob *sp; char *q; { return sp->_ptr < q + sp->_cnt; }
int tle(sp, q) struct iob *sp; char *q; { return sp->_ptr <= q + sp->_cnt; }
int tgt(sp, q) struct iob *sp; char *q; { return sp->_ptr > q + sp->_cnt; }
int tge(sp, q) struct iob *sp; char *q; { return sp->_ptr >= q + sp->_cnt; }
int teq(sp, q) struct iob *sp; char *q; { return sp->_ptr == q + sp->_cnt; }
int tne(sp, q) struct iob *sp; char *q; { return sp->_ptr != q + sp->_cnt; }

int main()
{
	struct iob io;
	char buf[10];
	io._ptr = &buf[6];
	io._cnt = 3;
	/* buf[6] vs buf[0]+3 = buf[3]: ptr > base+cnt */
	if (tlt(&io, &buf[0]) != 0) return 1;
	if (tle(&io, &buf[0]) != 0) return 2;
	if (tgt(&io, &buf[0]) != 1) return 3;
	if (tge(&io, &buf[0]) != 1) return 4;
	if (teq(&io, &buf[0]) != 0) return 5;
	if (tne(&io, &buf[0]) != 1) return 6;

	io._ptr = &buf[3];
	/* buf[3] vs buf[0]+3 = buf[3]: equal */
	if (tlt(&io, &buf[0]) != 0) return 7;
	if (tle(&io, &buf[0]) != 1) return 8;
	if (tgt(&io, &buf[0]) != 0) return 9;
	if (tge(&io, &buf[0]) != 1) return 10;
	if (teq(&io, &buf[0]) != 1) return 11;
	if (tne(&io, &buf[0]) != 0) return 12;

	io._ptr = &buf[1];
	/* buf[1] vs buf[0]+3 = buf[3]: ptr < base+cnt */
	if (tlt(&io, &buf[0]) != 1) return 13;
	if (tle(&io, &buf[0]) != 1) return 14;
	if (tgt(&io, &buf[0]) != 0) return 15;
	if (tge(&io, &buf[0]) != 0) return 16;
	if (teq(&io, &buf[0]) != 0) return 17;
	if (tne(&io, &buf[0]) != 1) return 18;
	return 0;
}
