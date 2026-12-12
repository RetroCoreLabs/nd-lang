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

char *my_strchr(char *s, int c)
{
	while (*s != 0) {
		if (*s == c)
			return s;
		s = s + 1;
	}
	return 0;
}

int count_char(char *s, int c)
{
	int n;

	n = 0;
	while (*s != 0) {
		if (*s == c)
			n = n + 1;
		s = s + 1;
	}
	return n;
}

void to_upper(char *s)
{
	int c;

	while (*s != 0) {
		c = *s;
		if (c >= 97 && c <= 122) {
			c = c - 32;
			*s = c;
		}
		s = s + 1;
	}
}

int main()
{
	char buf[20];
	char *p;
	int n;

	my_strcpy(buf, "hello world");
	p = my_strchr(buf, 111);
	if (p == 0)
		return 1;
	if (*p != 111)
		return 2;

	n = count_char(buf, 108);
	if (n != 3)
		return 3;

	n = count_char(buf, 122);
	if (n != 0)
		return 4;

	n = count_char("aabbcc", 98);
	if (n != 2)
		return 5;

	my_strcpy(buf, "abcDEF");
	to_upper(buf);
	if (buf[0] != 65)
		return 6;
	if (buf[1] != 66)
		return 7;
	if (buf[2] != 67)
		return 8;
	if (buf[3] != 68)
		return 9;
	if (buf[4] != 69)
		return 10;
	if (buf[5] != 70)
		return 11;

	p = my_strchr(buf, 120);
	if (p != 0)
		return 12;

	my_strcpy(buf, "xyzxyz");
	p = my_strchr(buf, 121);
	if (*p != 121)
		return 13;

	p = p + 1;
	if (*p != 122)
		return 14;

	return 0;
}
