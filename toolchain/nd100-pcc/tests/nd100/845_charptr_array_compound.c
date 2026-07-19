/*
 * Compound assignment (+=, -=) of a char *[] element indexed by a
 * variable, including a variable amount.  Same Bug #128 family: the
 * char* arithmetic RHS lowers to a cptr helper call and the store-back
 * to the element must survive.  Returns 0 on success, else the first
 * failing check.
 */

char buf[16];
char *cp[4];
int idx;
int n;

main()
{
	idx = 2;
	cp[idx] = &buf[8];

	cp[idx] += 3;			/* -> buf+11 */
	if (cp[idx] - buf != 11)
		return 1;

	cp[idx] -= 5;			/* -> buf+6 */
	if (cp[idx] - buf != 6)
		return 2;

	n = 4;
	cp[idx] += n;			/* -> buf+10 */
	if (cp[idx] - buf != 10)
		return 3;

	n = 7;
	cp[idx] -= n;			/* -> buf+3 */
	if (cp[idx] - buf != 3)
		return 4;

	return 0;
}
