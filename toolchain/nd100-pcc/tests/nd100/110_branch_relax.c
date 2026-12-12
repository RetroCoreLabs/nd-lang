int big(int flag)
{
	int a, b, c, d, e, f, g, h;

	a = 1;
	b = 2;
	c = 3;
	d = 4;
	e = 5;
	f = 6;
	g = 7;
	h = 8;

	if (flag) {
		a = a + b;
		b = b + c;
		c = c + d;
		d = d + e;
		e = e + f;
		f = f + g;
		g = g + h;
		h = h + a;

		a = a + 10;
		b = b + 20;
		c = c + 30;
		d = d + 40;
		e = e + 50;
		f = f + 60;
		g = g + 70;
		h = h + 80;

		a = a - b;
		b = b - c;
		c = c - d;
		d = d - e;
		e = e - f;
		f = f - g;
		g = g - h;
		h = h - a;

		a = a + 11;
		b = b + 22;
		c = c + 33;
		d = d + 44;
		e = e + 55;
		f = f + 66;
		g = g + 77;
		h = h + 88;

		a = a - c;
		b = b - d;
		c = c - e;
		d = d - f;
		e = e - g;
		f = f - h;
		g = g - a;
		h = h - b;

		a = a + 100;
		b = b + 200;
		c = c + 1;
		d = d + 2;
		e = e + 3;
		f = f + 4;
		g = g + 5;
		h = h + 6;

		a = a - d;
		b = b - e;
		c = c - f;
		d = d - g;
		e = e - h;
		f = f - a;
		g = g - b;
		h = h - c;

		a = a + 7;
		b = b + 8;
		c = c + 9;
		d = d + 10;
		e = e + 11;
		f = f + 12;
		g = g + 13;
		h = h + 14;

		a = a - e;
		b = b - f;
		c = c - g;
		d = d - h;
		e = e - a;
		f = f - b;
		g = g - c;
		h = h - d;

		a = a + 15;
		b = b + 16;
		c = c + 17;
		d = d + 18;
		e = e + 19;
		f = f + 20;
		g = g + 21;
		h = h + 22;

		a = a + b + c + d;
		e = e + f + g + h;
		a = a + e;
	} else {
		a = 42;
	}

	return a;
}

int main()
{
	return big(0);
}
