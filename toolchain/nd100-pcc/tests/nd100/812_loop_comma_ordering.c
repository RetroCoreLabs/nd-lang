/*
 * Bug #119 regression: within the re-evaluated comma condition, the
 * left operand's side effect must be visible to the right operand on
 * every iteration (left-to-right ordering preserved, not just present).
 * Here the comma's left advances an index and the right reads through
 * it, so a frozen or mis-ordered left operand gives the wrong answer.
 * main() returns the number of FAILED sub-tests.
 */

int g_data[6];

int
t1()
{
	int i, n, sum;

	g_data[0] = 10;
	g_data[1] = 20;
	g_data[2] = 30;
	g_data[3] = 40;
	g_data[4] = 0;	/* sentinel */

	i = -1;
	n = 0;
	sum = 0;
	/* left: ++i (advance index); right: read g_data[i], stop at sentinel */
	while (i = i + 1, g_data[i] != 0) {
		sum = sum + g_data[i];
		n++;
		if (n > 50)
			break;
	}
	/* visits 10,20,30,40 then 0 stops -> n==4, sum==100, i==4 */
	if (n == 4 && sum == 100 && i == 4)
		return 0;
	return 1;
}

int
main()
{
	return t1();
}
