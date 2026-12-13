/*
 * Nested int * / % whose right operand also needs register A:
 * (a*b)*(c*d), (a%7)-(b%7), (a^b)%(c%d).
 *
 * The left value was kept in A across the right operand: the DIV/MOD
 * templates wrote A without declaring it (now NLEFT(RegA) + copy to D),
 * and gencode() moved an NLEFT operand into A before the other leg that
 * needs A too (now deferspecial() in mip/regs.c, used by insnwalk() and
 * gencode()).  Wrong results in HEAD bfa9f06 and the Jul 2026 compiler.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

int a, b, c, d, r;
long gl0, gl1;
signed char lsc;
unsigned lu;
int gi0;

main()
{
	a = 3; b = 5; c = 7; d = 11;
	r = (a * b) * (c * d);
	if (r != 1155)
		return 1;
	r = (a ^ b) * (c * d);
	if (r != 6 * 77)
		return 2;
	r = (a ^ b) % (c % d);
	if (r != 6)
		return 3;
	r = (a + b) / (d / c);
	if (r != 8)
		return 4;
	r = (a * b) / (d % c);
	if (r != 3)
		return 5;
	a = 101; b = 23;
	r = (a % 7) - (b % 7);
	if (r != 1)
		return 6;
	r = (a / 7) - (b / 7);
	if (r != 11)
		return 7;
	gi0 = 3; gl0 = 2147483647L; gl1 = 255L; lsc = 127; lu = 255;
	r = ((!lsc) ^ (gl1 < gl0)) % ((gi0 & lu) % ((unsigned)7));
	if (r != 1)
		return 8;
	return 0;
}
