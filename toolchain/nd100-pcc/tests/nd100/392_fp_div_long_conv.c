/* Fix: FP div where operands are long cast to double.
 * Pattern from df.c: (double)used / (double)availblks * 100.0
 * SCONV(long->double) produces SCREG via Zm zzzcode.
 */
long used;
long availblks;
int pct;

foo()
{
	used = 750;
	availblks = 1000;
	/* (double)750 / (double)1000 * 100.0 = 75.0 -> int 75 */
	pct = (double)used / (double)availblks * 100.0;
}

main()
{
	foo();
	if (pct != 75)
		return 1;
	return 0;
}
