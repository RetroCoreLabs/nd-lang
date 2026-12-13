/*
 * Fix #127 regression: char-aligned struct copy of varying sizes at an odd
 * offset.  Exercises the byte-copy loop over different byte counts (1,2,3,5,8,
 * 13) including odd and even counts.  Each nested struct sits at odd offset 1.
 *
 * Returns 0 on success; non-zero identifies the first failing case.
 */

struct i1  { char b[1]; };
struct i2  { char b[2]; };
struct i3  { char b[3]; };
struct i5  { char b[5]; };
struct i8  { char b[8]; };
struct i13 { char b[13]; };

struct s1  { char a; struct i1  ch; char tail; } S1;
struct s2  { char a; struct i2  ch; char tail; } S2;
struct s3  { char a; struct i3  ch; char tail; } S3;
struct s5  { char a; struct i5  ch; char tail; } S5;
struct s8  { char a; struct i8  ch; char tail; } S8;
struct s13 { char a; struct i13 ch; char tail; } S13;

struct i1  d1  = { 1 };
struct i2  d2  = { 1, 2 };
struct i3  d3  = { 1, 2, 3 };
struct i5  d5  = { 1, 2, 3, 4, 5 };
struct i8  d8  = { 1, 2, 3, 4, 5, 6, 7, 8 };
struct i13 d13 = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 };

int
vrfy(p, n)
	char *p;
	int n;
{
	int i;
	for (i = 0; i < n; i++) {
		if ((p[i] & 0377) != i + 1)
			return 1;
	}
	return 0;
}

int
main()
{
	S1.a = 0252; S1.tail = 0125; S1.ch = d1;
	if (vrfy((char *)&S1.ch, 1)) return 1;
	if ((S1.a & 0377) != 0252 || (S1.tail & 0377) != 0125) return 2;

	S2.a = 0252; S2.tail = 0125; S2.ch = d2;
	if (vrfy((char *)&S2.ch, 2)) return 3;
	if ((S2.a & 0377) != 0252 || (S2.tail & 0377) != 0125) return 4;

	S3.a = 0252; S3.tail = 0125; S3.ch = d3;
	if (vrfy((char *)&S3.ch, 3)) return 5;
	if ((S3.a & 0377) != 0252 || (S3.tail & 0377) != 0125) return 6;

	S5.a = 0252; S5.tail = 0125; S5.ch = d5;
	if (vrfy((char *)&S5.ch, 5)) return 7;
	if ((S5.a & 0377) != 0252 || (S5.tail & 0377) != 0125) return 8;

	S8.a = 0252; S8.tail = 0125; S8.ch = d8;
	if (vrfy((char *)&S8.ch, 8)) return 9;
	if ((S8.a & 0377) != 0252 || (S8.tail & 0377) != 0125) return 10;

	S13.a = 0252; S13.tail = 0125; S13.ch = d13;
	if (vrfy((char *)&S13.ch, 13)) return 11;
	if ((S13.a & 0377) != 0252 || (S13.tail & 0377) != 0125) return 12;

	return 0;
}
