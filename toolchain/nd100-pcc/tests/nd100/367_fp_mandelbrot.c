/* Test: Mandelbrot set ASCII renderer using FP hardware */
/* Computes a 40x20 Mandelbrot and checksums the output */
/* Uses pure FP loop counters to avoid SCONV int->double */

int checksum;

/* map iteration count 0..15 to ASCII density character */
int iter_to_char(n)
int n;
{
	if (n >= 15) return ' ';
	if (n >= 13) return '.';
	if (n >= 11) return ':';
	if (n >= 9) return '-';
	if (n >= 7) return ';';
	if (n >= 5) return '+';
	if (n >= 4) return '*';
	if (n >= 3) return '#';
	if (n >= 2) return '%';
	if (n >= 1) return '@';
	return '@';
}

int mandel_iter(cr, ci)
double cr, ci;
{
	double zr, zi, zr2, zi2, tr;
	int i;

	zr = 0.0;
	zi = 0.0;
	for (i = 0; i < 16; i++) {
		zr2 = zr * zr;
		zi2 = zi * zi;
		/* check |z|^2 > 4.0 */
		tr = zr2 + zi2;
		if (tr > 4.0)
			return i;
		/* z = z*z + c */
		tr = zr2 - zi2;
		tr = tr + cr;
		zi = zr * zi;
		zi = zi + zi;
		zi = zi + ci;
		zr = tr;
	}
	return 16;
}

int main()
{
	double cr, ci;
	double xmin, xstep, ymin, ystep;
	int row, col, iter, ch;

	checksum = 0;

	/* viewport: real [-2.0, 0.8], imag [-1.0, 1.0] */
	/* 40 columns, 20 rows */
	xmin = -2.0;
	xstep = 0.07;
	ymin = -1.0;
	ystep = 0.1;

	ci = ymin;
	for (row = 0; row < 20; row++) {
		cr = xmin;
		for (col = 0; col < 40; col++) {
			iter = mandel_iter(cr, ci);
			ch = iter_to_char(iter);
			checksum = checksum + ch;
			cr = cr + xstep;
		}
		checksum = checksum + 10;
		ci = ci + ystep;
	}

	/* expected checksum mod 256 */
	/* checksum accumulates ASCII values of all chars + newlines */
	checksum = checksum & 255;

	return checksum;
}
