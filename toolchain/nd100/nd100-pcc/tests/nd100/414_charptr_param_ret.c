/* Charptr as function parameter and return value.
 * char* params are 2 words on stack. Return in TX.
 */
char g[10];

char *
identity(p)
char *p;
{
	return p;
}

int
read_at(p, idx)
char *p;
int idx;
{
	return p[idx];
}

void
write_at(p, idx, val)
char *p;
int idx;
int val;
{
	p[idx] = val;
}

main()
{
	char *p, *q;

	p = g;
	p[0] = 72;
	p[1] = 101;
	p[5] = 99;

	q = identity(p);
	if (q != p) return 1;

	if (read_at(p, 0) != 72) return 2;
	if (read_at(p, 1) != 101) return 3;
	if (read_at(p, 5) != 99) return 4;

	write_at(p, 3, 77);
	if (p[3] != 77) return 5;

	return 0;
}
