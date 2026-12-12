/*
 * Conversions between char (unsigned under -xuchar) and signed char.
 * (signed char) of an unsigned char stopped ccom with "Cannot generate
 * code, op SCONV": no template converted between the two.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

char luc;
signed char lsc;
int r;

main()
{
	char c;

	luc = 200;
	r = (signed char)luc;
	if (r != -56)
		return 1;
	c = 130;
	r = (signed char)c;
	if (r != -126)
		return 2;
	lsc = -3;
	r = (char)lsc;
	if (r != 253)
		return 3;
	lsc = (signed char)luc;
	if (lsc != -56)
		return 4;
	luc = (char)lsc;
	if (luc != 200)
		return 5;
	return 0;
}
