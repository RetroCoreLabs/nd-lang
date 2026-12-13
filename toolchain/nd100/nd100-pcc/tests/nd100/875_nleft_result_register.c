/*
 * The result of an RLEFT template with NLEFT(reg) is in reg, also when
 * the allocator gave the node another register: long shifts (NLEFT(AD))
 * converted to int or char afterwards.
 *
 * gencode() (mip/reader.c) only moved the result out of the special
 * register when the template said NRES; the long shift templates do
 * not, so the parent read the stale pre-shift value from TX:
 * ((gl1 & guc1) << 13) gave 1.  Now NLEFT+RLEFT (and NRIGHT+RRIGHT)
 * count as NRES.  Wrong results in HEAD bfa9f06 and the Jul 2026
 * compiler.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

long gl1;
char guc1;
unsigned long gul1;
unsigned lu;

main()
{
	int r;
	char c;
	long lr;

	gl1 = 1L;
	guc1 = 255;
	r = (((gl1 & guc1) << 13) >> 0);
	if (r != 8192)
		return 1;
	gul1 = 2L;
	lu = 7;
	c = ((gul1 ^ lu) >> 19);
	if (c != 0)
		return 2;
	gl1 = 2147483647L;
	lu = 3409;
	lr = (((~gl1) + (~lu)) << 8);
	if (lr != 15904256L)
		return 3;
	gl1 = 0x12345L;
	r = (gl1 << 4) >> 1;
	if (r != (int)0x1a28)
		return 4;
	return 0;
}
