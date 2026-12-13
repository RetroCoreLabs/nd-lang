/* STASG through pointer with moderate struct member offsets */
/* Tests offsets within X-relative range but non-trivial */

struct small { int a; int b; };

struct medium {
	int pad[60];
	struct small tail;
};

/* Member offset of tail is 60 words -- within range but non-trivial */
copy_medium_member(p, q)
	struct medium *p, *q;
{
	p->tail = q->tail;
}

static struct medium gmed;

main()
{
	struct medium m1, m2;

	/* Case 1: copy member between two pointers */
	m1.tail.a = 0;
	m1.tail.b = 0;
	m2.tail.a = 777;
	m2.tail.b = 888;
	copy_medium_member(&m1, &m2);
	if (m1.tail.a != 777) return 1;
	if (m1.tail.b != 888) return 2;

	/* Verify no corruption of padding */
	m1.pad[0] = 42;
	m1.pad[59] = 99;
	m2.tail.a = 123;
	m2.tail.b = 456;
	copy_medium_member(&m1, &m2);
	if (m1.tail.a != 123) return 3;
	if (m1.tail.b != 456) return 4;
	if (m1.pad[0] != 42) return 5;
	if (m1.pad[59] != 99) return 6;

	return 21;
}
