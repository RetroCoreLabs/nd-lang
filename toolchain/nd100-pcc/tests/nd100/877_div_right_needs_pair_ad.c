/*
 * An int / whose right operand converts a long to char: the long goes
 * through the pair AD, which contains A, where the dividend waits.
 * Also -(unsigned) * int and (signed char)(-long).
 *
 * deferspecial() (mip/regs.c) compared only register numbers: NLEFT(AD)
 * in the right operand did not count as needing A, the dividend was
 * moved into A early and overwritten (254 / 101 gave a wrong quotient).
 * It now also counts a register pair that contains the register.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

char guc1, guc0;
unsigned long gul1;
unsigned lu, gu1;
int li;
long ll;

main()
{
	signed char s; char c; long r; int t;

	guc1 = 254; gul1 = 100L; lu = 65535;
	t = (lu > ((signed char)-2));
	if (t != 1)
		return 1;
	t = ((lu > ((signed char)-2)) | ((char)gul1));
	if (t != 101)
		return 2;
	s = (guc1 / ((lu > ((signed char)-2)) | ((char)gul1)));
	if (s != 2)
		return 3;
	gu1 = 65534; gul1 = -100L; li = -32767 - 1;
	c = ((-(gu1)) * ((!li) ^ ((int)gul1)));
	if (c != 56)
		return 4;
	guc0 = 20; ll = 1544928291L;
	t = (signed char)(-(ll));
	if (t != -35)
		return 5;
	r = (guc0 * ((signed char)(-(ll))));
	if (r != -700L)
		return 6;
	return 0;
}
