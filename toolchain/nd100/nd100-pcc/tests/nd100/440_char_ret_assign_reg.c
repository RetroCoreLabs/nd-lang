/* Bug 046 regression: char function result assigned to register variable.
 * Ensures ASSIGN SAREG TUCHAR, SAREG TUCHAR template works for
 * register-to-register char moves.
 */
char getflag();
char getflag() { return 42; }

main()
{
	char f;
	int x;
	f = getflag();
	x = f;
	if (x != 42) return 1;
	f = getflag();
	if (f != 42) return 2;
	return 0;
}
