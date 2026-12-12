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

void my_strcat(char *dst, char *src)
{
	while (*dst != 0)
		dst = dst + 1;
	my_strcpy(dst, src);
}

int main()
{
	char buf[20];

	my_strcpy(buf, "abc");
	my_strcat(buf, "def");
	if (my_strlen(buf) != 6)
		return 1;
	if (buf[0] != 97)
		return 2;
	if (buf[3] != 100)
		return 3;
	if (buf[5] != 102)
		return 4;
	if (buf[6] != 0)
		return 5;

	my_strcat(buf, "g");
	if (my_strlen(buf) != 7)
		return 6;
	if (buf[6] != 103)
		return 7;

	my_strcpy(buf, "");
	my_strcat(buf, "XY");
	if (buf[0] != 88)
		return 8;
	if (buf[1] != 89)
		return 9;
	if (my_strlen(buf) != 2)
		return 10;

	return 0;
}
