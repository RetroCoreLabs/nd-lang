int data[10];
int gint;

int
main()
{
	char *p;
	int local;

	p = (char *)data;

	gint = (int)p;
	local = (int)(p + 5);

	if (local - gint != 5) return 1;

	gint = (int)(p + 3);
	if (gint - (int)p != 3) return 2;

	local = (int)(p + 7);
	gint = (int)(p + 2);
	if (local - gint != 5) return 3;

	return 21;
}
