/*
 * Test 726: Char buffer (byte array) in far zone.
 * char buf[256] = 128 words, definitely in far zone.
 * Tests indexed byte access through far-zone base.
 *
 * Checks:
 *  1 - buf[0] wrong
 *  2 - buf[1] wrong
 *  3 - buf[127] wrong (last word, first byte)
 *  4 - buf[255] wrong (last byte)
 *  5 - loop fill/check failed
 * 53 - all pass
 */

int main()
{
	char buf[256];
	int i;
	/* 128 words + 1 int + 8 + 5 = 142, spill active */

	buf[0] = 65;
	buf[1] = 66;
	buf[127] = 90;
	buf[255] = 33;

	if (buf[0] != 65) return 1;
	if (buf[1] != 66) return 2;
	if (buf[127] != 90) return 3;
	if (buf[255] != 33) return 4;

	/* fill first 10 bytes */
	i = 0;
	while (i < 10) {
		buf[i] = 48 + i;
		i = i + 1;
	}
	/* verify */
	if (buf[0] != 48) return 5;
	if (buf[9] != 57) return 5;

	return 53;
}
