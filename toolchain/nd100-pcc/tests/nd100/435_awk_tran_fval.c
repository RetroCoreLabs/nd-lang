/* Bug 042 variant: (long)vp->fval == vp->fval
 * From awk/tran.c: tests if double has integer value.
 * Same AD/TAD overlap as pow.c.
 */
struct val { double fval; int tval; };

int is_integer(vp)
struct val *vp;
{
	if ((long)vp->fval == vp->fval)
		return 1;
	return 0;
}

main()
{
	struct val v;
	v.fval = 5.0;
	v.tval = 0;
	if (is_integer(&v) != 1) return 1;
	return 0;
}
