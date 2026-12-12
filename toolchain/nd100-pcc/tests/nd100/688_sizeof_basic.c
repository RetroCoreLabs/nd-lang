/* sizeof audit: basic types
 * Verify sizeof returns 8-bit byte counts (PDP-11 compatible).
 * sizeof(char)=1, sizeof(int)=2, sizeof(long)=4, sizeof(short)=2.
 */
int
main()
{
	if (sizeof(char) != 1) return 1;
	if (sizeof(unsigned char) != 1) return 2;
	if (sizeof(int) != 2) return 3;
	if (sizeof(unsigned int) != 2) return 4;
	if (sizeof(short) != 2) return 5;
	if (sizeof(unsigned short) != 2) return 6;
	if (sizeof(long) != 4) return 7;
	if (sizeof(unsigned long) != 4) return 8;
	return 0;
}
