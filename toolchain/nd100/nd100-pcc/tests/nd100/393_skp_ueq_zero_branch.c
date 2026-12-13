/* Bug 021: skp da ueq 0 branch target inversion
 * Reported: if (result) where result comes from a function call
 * has TRUE/FALSE jump targets swapped around skp da ueq 0.
 * Tests if (func()), if (var), if (!var), while(var) patterns.
 */
int returns_one() { return 1; }
int returns_zero() { return 0; }

test_if_nonzero()
{
	int result;
	result = returns_one();
	if (result)
		return 10;
	else
		return 20;
}

test_if_zero()
{
	int result;
	result = returns_zero();
	if (result)
		return 10;
	else
		return 20;
}

test_if_direct()
{
	if (returns_one())
		return 30;
	else
		return 40;
}

test_if_not()
{
	int result;
	result = returns_zero();
	if (!result)
		return 50;
	else
		return 60;
}

test_while()
{
	int count;
	count = 3;
	while (count) {
		count = count - 1;
	}
	return count;
}

main()
{
	if (test_if_nonzero() != 10)
		return 1;
	if (test_if_zero() != 20)
		return 2;
	if (test_if_direct() != 30)
		return 3;
	if (test_if_not() != 50)
		return 4;
	if (test_while() != 0)
		return 5;
	return 0;
}
