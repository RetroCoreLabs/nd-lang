/* Charptr as struct member: read/write char* in structs.
 * struct { char *p; } occupies 2 words for the pointer.
 */
char buf[10];

struct node {
	int val;
	char *name;
	int next;
};

struct node n1;

int test_struct_charptr()
{
	char *p;

	p = buf;
	p[0] = 65;
	p[1] = 66;
	p[2] = 0;

	n1.val = 42;
	n1.name = buf;
	n1.next = 99;

	if (n1.val != 42) return 1;
	if (n1.next != 99) return 2;

	p = n1.name;
	if (p[0] != 65) return 3;
	if (p[1] != 66) return 4;
	if (p[2] != 0) return 5;

	return 0;
}

main()
{
	return test_struct_charptr();
}
