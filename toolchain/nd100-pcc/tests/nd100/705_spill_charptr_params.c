/*
 * Test 705: Char pointer (2-word) parameters with spill.
 * char* is 2 words (T=word addr, X=byte index).
 * With spill active, both words of the charptr param
 * must come from the stack, not BSS.
 *
 * Checks:
 *  1 - charptr param deref wrong
 *  2 - second charptr param deref wrong
 *  3 - char value at offset wrong
 *  4 - combined check wrong
 * 21 - all pass
 */

int dummy(x)
	int x;
{
	return x;
}

int test_charptr(s, t)
	char *s;
	char *t;
{
	int buf[120];
	int c1, c2;

	buf[0] = 1;
	buf[119] = 2;

	dummy(buf[0]);

	c1 = s[0];
	c2 = t[0];

	if (c1 != 65) return 1;
	if (c2 != 66) return 2;
	if (s[1] != 66) return 3;
	if (c1 + c2 != 131) return 4;

	return 21;
}

main()
{
	char msg1[4];
	char msg2[4];

	msg1[0] = 65;
	msg1[1] = 66;
	msg1[2] = 0;
	msg2[0] = 66;
	msg2[1] = 67;
	msg2[2] = 0;

	return test_charptr(msg1, msg2);
}
