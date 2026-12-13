/* Comprehensive STASG through pointer variants */
/* Tests all combinations: ptr deref LHS/RHS, member access, pre/post dec */
struct pair { int a; int b; };

static struct pair g1, g2;
static struct pair arr[4];

/* Case 1: *p = *q (both pointer deref, no member offset) */
copy_deref(p, q)
	struct pair *p, *q;
{
	*p = *q;
}

/* Case 2: *p = local (pointer deref dest, stack source) */
copy_to_ptr(p)
	struct pair *p;
{
	struct pair tmp;
	tmp.a = 42;
	tmp.b = 99;
	*p = tmp;
}

/* Case 3: local = *p (pointer deref source, stack dest) */
copy_from_ptr(p, out_a, out_b)
	struct pair *p;
	int *out_a, *out_b;
{
	struct pair tmp;
	tmp = *p;
	*out_a = tmp.a;
	*out_b = tmp.b;
}

/* Case 4: p->field_struct = q->field_struct (member offset both sides) */
struct outer { int x; struct pair inner; int y; };

copy_member(p, q)
	struct outer *p, *q;
{
	p->inner = q->inner;
}

/* Case 5: *p++ = *q++ (post-increment both) */
copy_postinc(p, q)
	struct pair *p, *q;
{
	*p++ = *q++;
}

/* Case 6: *--p = *--q (pre-decrement both) */
copy_predec(p, q)
	struct pair *p, *q;
{
	*--p = *--q;
}

/* Case 7: arr[i] = *p (array element = deref) */
copy_arr_from_ptr(i, p)
	int i;
	struct pair *p;
{
	arr[i] = *p;
}

/* Case 8: *p = global (pointer deref dest, global source) */
copy_global_to_ptr(p)
	struct pair *p;
{
	*p = g1;
}

/* Case 9: global = *p (global dest, pointer deref source) */
copy_ptr_to_global(p)
	struct pair *p;
{
	g2 = *p;
}

/* Case 10: loop shift (the mfree pattern) */
shift_right(start, end)
	struct pair *start, *end;
{
	struct pair *bp, *ep;
	bp = end;
	ep = end - 1;
	for (; ep >= start; *bp-- = *ep--)
		;
}

main()
{
	struct pair x, y;
	struct outer o1, o2;
	int va, vb;

	/* Case 1: *p = *q */
	x.a = 10; x.b = 20;
	y.a = 0; y.b = 0;
	copy_deref(&y, &x);
	if (y.a != 10) return 1;
	if (y.b != 20) return 2;

	/* Case 2: *p = local */
	y.a = 0; y.b = 0;
	copy_to_ptr(&y);
	if (y.a != 42) return 3;
	if (y.b != 99) return 4;

	/* Case 3: local = *p */
	x.a = 55; x.b = 66;
	va = 0; vb = 0;
	copy_from_ptr(&x, &va, &vb);
	if (va != 55) return 5;
	if (vb != 66) return 6;

	/* Case 4: member offset both sides */
	o1.x = 1; o1.inner.a = 77; o1.inner.b = 88; o1.y = 2;
	o2.x = 0; o2.inner.a = 0; o2.inner.b = 0; o2.y = 0;
	copy_member(&o2, &o1);
	if (o2.inner.a != 77) return 7;
	if (o2.inner.b != 88) return 8;
	if (o2.x != 0) return 9;
	if (o2.y != 0) return 10;

	/* Case 5: post-increment */
	arr[0].a = 0; arr[0].b = 0;
	x.a = 33; x.b = 44;
	copy_postinc(&arr[0], &x);
	if (arr[0].a != 33) return 11;
	if (arr[0].b != 44) return 12;

	/* Case 6: pre-decrement */
	arr[1].a = 0; arr[1].b = 0;
	x.a = 55; x.b = 66;
	copy_predec(&arr[2], &x + 1);
	if (arr[1].a != 55) return 13;
	if (arr[1].b != 66) return 14;

	/* Case 8: *p = global */
	g1.a = 111; g1.b = 222;
	y.a = 0; y.b = 0;
	copy_global_to_ptr(&y);
	if (y.a != 111) return 15;
	if (y.b != 222) return 16;

	/* Case 9: global = *p */
	x.a = 333; x.b = 444;
	g2.a = 0; g2.b = 0;
	copy_ptr_to_global(&x);
	if (g2.a != 333) return 17;
	if (g2.b != 444) return 18;

	/* Case 10: loop shift (mfree pattern) */
	arr[0].a = 10; arr[0].b = 100;
	arr[1].a = 20; arr[1].b = 200;
	arr[2].a = 30; arr[2].b = 300;
	arr[3].a = 0; arr[3].b = 0;
	shift_right(&arr[0], &arr[3]);
	if (arr[1].a != 10) return 19;
	if (arr[1].b != 100) return 20;

	return 21;
}
