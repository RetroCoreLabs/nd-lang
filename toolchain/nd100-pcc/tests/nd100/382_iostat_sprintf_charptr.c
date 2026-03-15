/* Regression: iostat SCONV charptr->long cast
 * Pattern: lseek(fd, (long)charptr_val, 0)
 * Needs SCONV INBREG entry for TPTRTO|TCHAR|TUCHAR -> TLONG
 * since both are CLASSB pairs (2 words, reinterpret).
 */
long cast_charptr(p)
char *p;
{
	return (long)p;
}

main()
{
	char buf[4];
	long v;
	buf[0] = 'A';
	v = cast_charptr(buf);
	if (v == 0) return 1;
	return 0;
}
