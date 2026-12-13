/*
 * Bug #119 regression: comma operator whose LEFT operand is a bare
 * function call (a side effect, not an assignment).  This must also be
 * re-evaluated every iteration.  The bump() call advances a global on
 * each iteration; if it were hoisted, the global would only move once.
 * main() returns the number of FAILED sub-tests.
 */

int g_acc;
int g_step;

int
bump()
{
	g_acc = g_acc + g_step;
	return g_acc;
}

/* while (bump(), g_acc < 10) -- left operand is a void-ish call */
int
w1()
{
	int n;

	g_acc = 0;
	g_step = 3;
	n = 0;
	while (bump(), g_acc < 10) {
		n++;
		if (n > 50)
			break;
	}
	/* g_acc: 3,6,9 go then 12 stops -> n==3, g_acc==12 */
	if (n == 3 && g_acc == 12)
		return 0;
	return 1;
}

int
main()
{
	return w1();
}
