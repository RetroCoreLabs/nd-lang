/*
 * Bug #120 family: a non-trivial array index in a loop controlling
 * expression must NOT be hoisted out of the loop when the index
 * variable is reassigned each iteration.  clocal()/classb_reduce
 * extract such indices to a TEMP via ecomp(), which (inside a loop
 * condition) would emit the computation BEFORE the loop-test label
 * and freeze it.  This file exercises the masked-index pattern
 * arr[(c)&0377] across every loop construct.
 *
 * main() returns the number of FAILED sub-tests (exit 0 == all pass).
 */

char cls[256];		/* classification table: 1 == "skip me" */
int gi;
char ibuf[16];

int
nextv()
{
	return ibuf[gi++];
}

/* ibuf = three 0x20 ("skip") bytes then 0x78 ('x', not skip) then 0 */
setup()
{
	cls[040] = 1;		/* 0x20 is a skip char */
	cls[0170] = 0;		/* 0x78 is not */
	ibuf[0] = 040;
	ibuf[1] = 040;
	ibuf[2] = 040;
	ibuf[3] = 0170;
	ibuf[4] = 0;
	gi = 0;
}

/* while: skip leading "skip" chars */
int
v_while()
{
	register char c;
	int n;

	setup();
	n = 0;
	c = 0;
	while (c = nextv(), cls[(c) & 0377]) {
		n++;
		if (n > 50)
			break;
	}
	if (n == 3 && (c & 0377) == 0170)
		return 0;
	return 1;
}

/* for: same, controlling expression in the middle clause */
int
v_for()
{
	register char c;
	int n;

	setup();
	n = 0;
	c = 0;
	for (; c = nextv(), cls[(c) & 0377]; ) {
		n++;
		if (n > 50)
			break;
	}
	if (n == 3 && (c & 0377) == 0170)
		return 0;
	return 1;
}

/* do/while: condition at the bottom, still re-evaluated each time */
int
v_dowhile()
{
	register char c;
	int n;

	setup();
	n = 0;
	c = 0;
	do {
		n++;
		if (n > 50)
			break;
	} while (c = nextv(), cls[(c) & 0377]);
	/* body runs once per char incl. the terminating 'x': 4 iters */
	if (n == 4 && (c & 0377) == 0170)
		return 0;
	return 1;
}

/* standalone: index frozen form -- while (arr[(c)&0377]) c = nextv(); */
int
v_standalone()
{
	register char c;
	int n;

	setup();
	c = ibuf[0];
	gi = 1;
	n = 0;
	while (cls[(c) & 0377]) {
		c = nextv();
		n++;
		if (n > 50)
			break;
	}
	if (n == 3 && (c & 0377) == 0170)
		return 0;
	return 1;
}

/* continue: the masked index must re-evaluate on the continue edge too */
int
v_continue()
{
	register char c;
	int n, seen;

	setup();
	n = 0;
	seen = 0;
	while (c = nextv(), cls[(c) & 0377]) {
		seen++;
		if (seen == 2)
			continue;
		n++;
		if (n > 50)
			break;
	}
	/* 3 skip chars seen; one (the 2nd) hits continue -> n==2 */
	if (seen == 3 && n == 2 && (c & 0377) == 0170)
		return 0;
	return 1;
}

int
main()
{
	int fails;

	fails = 0;
	fails = fails + v_while();
	fails = fails + v_for();
	fails = fails + v_dowhile();
	fails = fails + v_standalone();
	fails = fails + v_continue();
	return fails;
}
