/*
 * Post-increment and pre-decrement of a char *[] element indexed by a
 * variable.  The RHS char* arithmetic lowers to a cptr_add/cptr_sub
 * helper call; the store-back to the element must not be dropped (Bug
 * #128 family).  Returns 0 on success, else the first failing check.
 */

char buf[16];
char *cp[4];
int idx;

main()
{
	idx = 1;
	cp[idx] = &buf[4];

	cp[idx]++;			/* -> buf+5 */
	if (cp[idx] - buf != 5)
		return 1;

	cp[idx]++;			/* -> buf+6 */
	if (cp[idx] - buf != 6)
		return 2;

	--cp[idx];			/* -> buf+5 */
	if (cp[idx] - buf != 5)
		return 3;

	cp[idx]--;			/* -> buf+4 */
	if (cp[idx] - buf != 4)
		return 4;

	return 0;
}
