/*
 * ?: whose operands are signed char and (unsigned) char.
 *
 * tymatch() (cc/ccom/trees.c) never promoted the operands of COLON, so
 * c ? (signed char)-100 : uc was typed unsigned char and gave 156.  The
 * operands are now promoted to int when their small types differ (same
 * type still keeps its type).  Wrong in HEAD bfa9f06 and the Jul 2026
 * compiler.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

signed char gsc0;
char guc1;
int r, t;

main()
{
	gsc0 = 5;
	guc1 = 200;
	t = (gsc0 ? ((signed char)-100) : guc1);
	if (t != -100)
		return 1;
	t = (gsc0 ? ((signed char)-100) : guc1) >> 8;
	if (t != -1)
		return 2;
	gsc0 = 0;
	t = (gsc0 ? ((signed char)-100) : guc1);
	if (t != 200)
		return 3;
	t = (guc1 ? guc1 : guc1);
	if (t != 200)
		return 4;
	return 0;
}
