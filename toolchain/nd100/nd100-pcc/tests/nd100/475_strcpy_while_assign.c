char *
my_strcpy(s1, s2)
char *s1, *s2;
{
	char *os1;
	os1 = s1;
	while (*s1++ = *s2++)
		;
	return os1;
}

main()
{
	char dst[10];
	char src[10];
	src[0] = 72;
	src[1] = 105;
	src[2] = 0;
	my_strcpy(dst, src);
	if (dst[0] != 72) return 1;
	if (dst[1] != 105) return 2;
	if (dst[2] != 0) return 3;
	return 0;
}
