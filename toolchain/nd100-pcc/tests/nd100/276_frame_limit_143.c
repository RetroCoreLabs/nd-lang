/* Test: frame ~143 words - fstab.c pattern */
/* char subline[256] = 256 bytes = 128 words on ND-100 */
/* Plus other locals, total ~143 words */

int
main()
{
	char subline[256];
	int i;
	int count;

	count = 0;
	for (i = 0; i < 256; i++)
		subline[i] = i;
	for (i = 0; i < 256; i++)
		count = count + subline[i];
	/* sum of 0..255 = 32640 */
	if (count != 32640)
		return 1;
	return 0;
}
