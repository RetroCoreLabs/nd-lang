/* STASG where source is pointer-indirect (non-B OREG base) */
/* Tests the src_base != RegB path in ZV */

struct rec { int x; int y; int z; };

static struct rec global_src;

/* local = *p where p is a parameter pointer */
copy_ptr_to_local(p, out)
	struct rec *p;
	struct rec *out;
{
	struct rec tmp;
	tmp = *p;
	*out = tmp;
}

/* Verify register struct ptr with struct assign */
copy_via_reg_ptr(dst, src)
	register struct rec *dst;
	struct rec *src;
{
	*dst = *src;
}

/* Chain: *a = *b = *c (if supported) */
/* Skipped -- Bug #100 STASG chain not supported */

/* Multiple member copies in one function */
struct container { struct rec first; struct rec second; };

swap_members(p)
	struct container *p;
{
	struct rec tmp;
	tmp = p->first;
	p->first = p->second;
	p->second = tmp;
}

main()
{
	struct rec a, b;
	struct container c;

	/* Case 1: copy pointer-indirect to local then out */
	a.x = 11; a.y = 22; a.z = 33;
	b.x = 0; b.y = 0; b.z = 0;
	copy_ptr_to_local(&a, &b);
	if (b.x != 11) return 1;
	if (b.y != 22) return 2;
	if (b.z != 33) return 3;

	/* Case 2: register struct pointer copy */
	a.x = 44; a.y = 55; a.z = 66;
	b.x = 0; b.y = 0; b.z = 0;
	copy_via_reg_ptr(&b, &a);
	if (b.x != 44) return 4;
	if (b.y != 55) return 5;
	if (b.z != 66) return 6;

	/* Case 3: swap members in struct */
	c.first.x = 100; c.first.y = 200; c.first.z = 300;
	c.second.x = 400; c.second.y = 500; c.second.z = 600;
	swap_members(&c);
	if (c.first.x != 400) return 7;
	if (c.first.y != 500) return 8;
	if (c.first.z != 600) return 9;
	if (c.second.x != 100) return 10;
	if (c.second.y != 200) return 11;
	if (c.second.z != 300) return 12;

	return 21;
}
