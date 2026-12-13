/*
 * Bug #120 family: besides the masked index arr[(c)&0377], several
 * other index shapes trigger the clocal()/classb_reduce extract-to-
 * TEMP path (MUL scaling, DIV/MOD, and compound multi-variable
 * indices).  Each must stay inside the loop when its inputs are
 * reassigned every iteration.
 *
 * main() returns the number of FAILED sub-tests (exit 0 == all pass).
 */

int gi;
char ibuf[16];

int
nextv()
{
	return ibuf[gi++];	/* 0, 2, 4, 6, ... (see setup) */
}

setup()
{
	ibuf[0] = 0;
	ibuf[1] = 2;
	ibuf[2] = 4;
	ibuf[3] = 6;
	ibuf[4] = 8;
	gi = 0;
}

/* MUL-scaled index: tbl[c * 2] where c changes each iteration.
 * tbl is int[] so the index is scaled by the element size and the
 * explicit *2 adds a real MUL that the reducer wants to extract. */
int g_tbl[32];

int
v_mul()
{
	register char c;
	int n, sum;

	ibuf[0] = 2;
	ibuf[1] = 4;
	ibuf[2] = 6;
	gi = 0;
	g_tbl[4] = 5;		/* c==2 -> 2*2==4 */
	g_tbl[8] = 5;		/* c==4 -> 4*2==8 */
	g_tbl[12] = 0;		/* c==6 -> 6*2==12 stop */
	n = 0;
	sum = 0;
	c = 0;
	while (c = nextv(), g_tbl[c * 2]) {
		sum = sum + g_tbl[c * 2];
		n++;
		if (n > 50)
			break;
	}
	/* c: 2 (tbl[4]=5), 4 (tbl[8]=5), 6 (tbl[12]=0 stop) -> n==2 sum==10 */
	if (n == 2 && sum == 10 && c == 6)
		return 0;
	return 1;
}

/* MOD index: tbl2[c % 8] where c changes each iteration. */
char g_tbl2[8];

int
v_mod()
{
	register char c;
	int n;

	ibuf[0] = 1;
	ibuf[1] = 9;		/* 9 % 8 == 1 */
	ibuf[2] = 17;		/* 17 % 8 == 1 */
	ibuf[3] = 3;		/* 3 % 8 == 3 */
	gi = 0;
	g_tbl2[1] = 1;		/* "continue" classification */
	g_tbl2[3] = 0;		/* stop */
	n = 0;
	c = 0;
	while (c = nextv(), g_tbl2[c % 8]) {
		n++;
		if (n > 50)
			break;
	}
	/* c: 1(tbl2[1]=1),9(tbl2[1]=1),17(tbl2[1]=1),3(tbl2[3]=0 stop) n==3 */
	if (n == 3 && c == 3)
		return 0;
	return 1;
}

/* compound 2-variable index: tbl3[base + (c & 7)] (count_var_leaves>1) */
char g_tbl3[16];

int
v_compound()
{
	register char c;
	int n, base;

	ibuf[0] = 1;
	ibuf[1] = 2;
	ibuf[2] = 3;
	ibuf[3] = 0;
	gi = 0;
	base = 4;
	g_tbl3[5] = 1;		/* base 4 + 1 */
	g_tbl3[6] = 1;		/* base 4 + 2 */
	g_tbl3[7] = 1;		/* base 4 + 3 */
	g_tbl3[4] = 0;		/* base 4 + 0 -> stop */
	n = 0;
	c = 0;
	while (c = nextv(), g_tbl3[base + (c & 7)]) {
		n++;
		if (n > 50)
			break;
	}
	/* c: 1,2,3 set then 0 (tbl3[4]=0) stop -> n==3 */
	if (n == 3 && c == 0)
		return 0;
	return 1;
}

int
main()
{
	int fails;

	fails = 0;
	fails = fails + v_mul();
	fails = fails + v_mod();
	fails = fails + v_compound();
	return fails;
}
