/* Test: all floating point comparison operators */

double small, big;
int result;

int main()
{
	small = 2.0;
	big = 5.0;
	result = 0;

	if (small < big)
		result = result + 1;
	if (small > big)
		result = result + 100;

	if (big > small)
		result = result + 2;
	if (big < small)
		result = result + 100;

	if (small <= big)
		result = result + 4;
	if (small >= big)
		result = result + 100;

	if (big >= small)
		result = result + 8;
	if (big <= small)
		result = result + 100;

	if (small != big)
		result = result + 16;
	if (small == big)
		result = result + 100;

	/* 1+2+4+8+16 = 31 */
	if (result != 31)
		return 1;
	return 0;
}
