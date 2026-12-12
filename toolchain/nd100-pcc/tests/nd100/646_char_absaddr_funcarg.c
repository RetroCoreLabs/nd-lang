/* Pass char member at absolute address as function argument. */

struct dev {
	int base;
	char status;
	int data;
};

int add(a, b)
int a, b;
{
	return a + b;
}

int main()
{
	int r;

	(*(struct dev *)0100).status = 15;
	(*(struct dev *)0100).data = 100;

	r = add((*(struct dev *)0100).status, (*(struct dev *)0100).data);
	if (r != 115) return 1;

	r = add((*(struct dev *)0100).status, 5);
	if (r != 20) return 2;

	return 0;
}
