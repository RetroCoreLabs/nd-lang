/* Test: COLORMAP with char array computed index */
/* Simplified crypt.c pattern - split compound index */
static char E[48];
static char block[66];
test()
{
	int i, j, c, temp, idx;
	for (i = 0; i < 2; i++) {
		for (j = 0; j < 6; j++) {
			idx = 6*i+j;
			temp = E[idx];
			E[idx] = E[idx+24];
			E[idx+24] = temp;
		}
	}
	for (i = 0; i < 11; i++) {
		c = 0;
		for (j = 0; j < 6; j++) {
			idx = 6*i+j;
			c = c + c;
			c = c | block[idx];
		}
	}
	return c;
}
int main()
{
	int i;
	for (i = 0; i < 48; i++) E[i] = i;
	for (i = 0; i < 66; i++) block[i] = i & 1;
	test();
	return 0;
}
