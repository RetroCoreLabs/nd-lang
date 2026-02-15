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

void reverse(char *s)
{
	char *e;
	char t;

	e = s;
	while (*e != 0)
		e = e + 1;
	e = e - 1;
	while (s < e) {
		t = *s;
		*s = *e;
		*e = t;
		s = s + 1;
		e = e - 1;
	}
}

void my_itoa(int n, char *buf)
{
	char *p;
	int neg;
	int digit;

	p = buf;
	neg = 0;
	if (n < 0) {
		neg = 1;
		n = -n;
	}
	if (n == 0) {
		*p = 48;
		p = p + 1;
	}
	while (n > 0) {
		digit = n - (n / 10) * 10;
		*p = 48 + digit;
		p = p + 1;
		n = n / 10;
	}
	if (neg) {
		*p = 45;
		p = p + 1;
	}
	*p = 0;
	reverse(buf);
}

int main()
{
	char buf[12];

	my_itoa(0, buf);
	if (buf[0] != 48)
		return 1;
	if (buf[1] != 0)
		return 2;

	my_itoa(42, buf);
	if (buf[0] != 52)
		return 3;
	if (buf[1] != 50)
		return 4;
	if (buf[2] != 0)
		return 5;
	if (my_strlen(buf) != 2)
		return 6;

	my_itoa(7, buf);
	if (buf[0] != 55)
		return 7;
	if (buf[1] != 0)
		return 8;

	my_itoa(255, buf);
	if (my_strlen(buf) != 3)
		return 9;
	if (buf[0] != 50)
		return 10;
	if (buf[1] != 53)
		return 11;
	if (buf[2] != 53)
		return 12;

	my_itoa(100, buf);
	if (buf[0] != 49)
		return 13;
	if (buf[1] != 48)
		return 14;
	if (buf[2] != 48)
		return 15;
	if (my_strlen(buf) != 3)
		return 16;

	return 0;
}
