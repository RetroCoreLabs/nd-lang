int my_strlen(char *s)
{
	int n;

	n = 0;
	while (*s != 0) {
		n = n + 1;
		s = s + 1;
	}
	return n;
}

void my_strcpy(char *dst, char *src)
{
	while (*src != 0) {
		*dst = *src;
		dst = dst + 1;
		src = src + 1;
	}
	*dst = 0;
}

int main()
{
	char buf[16];
	char *s;
	int len;

	s = "Hello";
	my_strcpy(buf, s);
	len = my_strlen(buf);
	if (len != 5)
		return 1;
	if (buf[0] != 72)
		return 2;
	if (buf[1] != 101)
		return 3;
	if (buf[4] != 111)
		return 4;
	if (buf[5] != 0)
		return 5;

	my_strcpy(buf, "AB");
	if (my_strlen(buf) != 2)
		return 6;
	if (buf[0] != 65)
		return 7;
	if (buf[1] != 66)
		return 8;
	if (buf[2] != 0)
		return 9;

	return 0;
}
