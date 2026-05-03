/* Bug: __ldiv scratch at B-43..B-50 overlaps locals when */
/* frame has > 40 words of variables. This test forces a */
/* live variable into the scratch zone and verifies it */
/* survives a long division. */

long g_result;

int test_scratch_overlap()
{
	int buf[45];
	int i;
	int save_i;
	long num;
	long den;
	long quot;
	int extra1, extra2, extra3, extra4;
	int extra5, extra6, extra7, extra8;

	for (i = 0; i < 45; i++)
		buf[i] = i + 1;

	/* Force many live variables to exhaust registers */
	extra1 = buf[0];
	extra2 = buf[10];
	extra3 = buf[20];
	extra4 = buf[30];
	extra5 = buf[40];
	extra6 = buf[41];
	extra7 = buf[42];
	extra8 = buf[43];

	/* save_i is allocated after buf+i+extras, */
	/* likely at B-58 or deeper, in scratch zone */
	save_i = extra1 + extra2;

	/* Long division calls __ldiv which uses B-43..B-50 */
	num = (long)extra3 * 100;
	den = (long)extra4;
	quot = num / den;
	g_result = quot;

	/* Use save_i AFTER __ldiv -- if corrupted, wrong result */
	return save_i + extra5 + extra6 + extra7 + extra8 +
	       (int)quot;
}

main()
{
	int r;

	r = test_scratch_overlap();
	/* extra1=1, extra2=11 -> save_i=12 */
	/* extra5=41, extra6=42, extra7=43, extra8=44 */
	/* num=21*100=2100, den=31, quot=2100/31=67 */
	/* result = 12 + 41 + 42 + 43 + 44 + 67 = 249 */
	if (r != 249)
		return 1;
	return 0;
}
