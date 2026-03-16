/* Bug 033: char array packing and sizing
 * On ND100, 2 chars pack per word. char[2]=1 word,
 * char[3]=2 words, char[4]=2 words, char[5]=3 words.
 * Tests sizeof, initialized globals, runtime access
 * via char pointers (lbyt/sbyt).
 *
 * sizeof(char) = 1 (byte), sizeof(int) = 2 (bytes)
 * sizeof(char[N]) = N (bytes)
 * Storage: ceil(N/2) words
 */

/* Test 1: sizeof values */
int test_sizeof()
{
	if (sizeof(char) != 1) return 1;
	if (sizeof(int) != 2) return 2;
	if (sizeof(char[2]) != 2) return 3;
	if (sizeof(char[4]) != 4) return 4;
	if (sizeof(char[5]) != 5) return 5;
	if (sizeof(char[10]) != 10) return 6;
	return 0;
}

/* Test 2: runtime char array write+read via pointer */
char gbuf[6];

int test_runtime()
{
	char *p;
	p = gbuf;
	p[0] = 72;
	p[1] = 101;
	p[2] = 108;
	p[3] = 108;
	p[4] = 111;
	p[5] = 0;
	if (p[0] != 72) return 10;
	if (p[1] != 101) return 11;
	if (p[2] != 108) return 12;
	if (p[4] != 111) return 13;
	if (p[5] != 0) return 14;
	return 0;
}

/* Test 3: struct with char after int - no padding */
struct s1 { int a; char b; int c; };
struct s1 gs1 = { 100, 0, 200 };

int test_struct_single_char()
{
	if (gs1.a != 100) return 20;
	if (gs1.c != 200) return 21;
	return 0;
}

main()
{
	int r;
	r = test_sizeof();
	if (r) return r;
	r = test_runtime();
	if (r) return r;
	r = test_struct_single_char();
	if (r) return r;
	return 0;
}
