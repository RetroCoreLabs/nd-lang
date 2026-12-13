/*
 * Constant folding (cc/ccom/trees.c conval(), cc/ccom/optim.c):
 * a constant typed unsigned but still holding a negative CONSZ value,
 * the type of a folded shift (left operand only), and two left shifts
 * by constants whose sum reaches the type size (they were merged into
 * one shift the assembler rejects: sad zin 066).
 *
 * Returns 0 on success, else the number of the first failing check.
 */

long gl0;
int gi;
unsigned gu;
int r1, r2, r3;

main()
{
	char c;
	long lr;
	int ir;

	r1 = ((signed char)-128) % ((unsigned)5278);
	if (r1 != 2072)
		return 1;
	r2 = (-128) % ((unsigned)5278);
	if (r2 != 2072)
		return 2;
	r3 = (-2) >> ((unsigned)1);
	if (r3 != -1)
		return 3;
	if (((unsigned)-2) >> 1 != 077777)
		return 4;
	if ((-1) > ((unsigned)5) != 1)
		return 5;
	gl0 = 5L;
	c = (((~gl0) << 26) << 28);
	if (c != 0)
		return 6;
	lr = (gl0 << 20) << 12;
	if (lr != 0L)
		return 7;
	gi = 3;
	ir = (gi << 9) << 8;
	if (ir != 0)
		return 8;
	gu = 0xffff;
	ir = (gu >> 9) >> 8;
	if (ir != 0)
		return 9;
	return 0;
}
