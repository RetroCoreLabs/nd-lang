
int up[15], down[15], rows[8], x[8];
int count;

void
queens(int c)
{
	int r;

	for (r = 0; r != 8; r++) {
		if (rows[r] && up[r - c + 7] && down[r + c]) {
			rows[r] = 0;
			up[r - c + 7] = 0;
			down[r + c] = 0;
			x[c] = r;
			if (c == 7)
				count++;
			else
				queens(c + 1);
			rows[r] = 1;
			up[r - c + 7] = 1;
			down[r + c] = 1;
		}
	}
}

int
main()
{
	int i;

	count = 0;
	for (i = 0; i != 8; i++)
		rows[i] = 1;
	for (i = 0; i != 15; i++) {
		up[i] = 1;
		down[i] = 1;
	}
	queens(0);
	return count;
}
