void my_memset(char *dst, int val, int n)
{
	while (n > 0) {
		*dst = val;
		dst = dst + 1;
		n = n - 1;
	}
}

void my_memcpy(char *dst, char *src, int n)
{
	while (n > 0) {
		*dst = *src;
		dst = dst + 1;
		src = src + 1;
		n = n - 1;
	}
}

int my_memcmp(char *a, char *b, int n)
{
	while (n > 0) {
		if (*a != *b) {
			if (*a < *b)
				return -1;
			return 1;
		}
		a = a + 1;
		b = b + 1;
		n = n - 1;
	}
	return 0;
}

int main()
{
	char buf[16];
	char buf2[16];
	int i;

	my_memset(buf, 65, 8);
	if (buf[0] != 65)
		return 1;
	if (buf[7] != 65)
		return 2;

	my_memset(buf, 0, 8);
	if (buf[0] != 0)
		return 3;
	if (buf[7] != 0)
		return 4;

	i = 0;
	while (i < 8) {
		buf[i] = 40 + i;
		i = i + 1;
	}
	if (buf[0] != 40)
		return 5;
	if (buf[7] != 47)
		return 6;

	my_memcpy(buf2, buf, 8);
	if (buf2[0] != 40)
		return 7;
	if (buf2[7] != 47)
		return 8;

	if (my_memcmp(buf, buf2, 8) != 0)
		return 9;

	buf2[3] = 0;
	if (my_memcmp(buf, buf2, 8) != 1)
		return 10;

	buf2[3] = 127;
	if (my_memcmp(buf, buf2, 8) != -1)
		return 11;

	if (my_memcmp(buf, buf2, 3) != 0)
		return 12;

	return 0;
}
