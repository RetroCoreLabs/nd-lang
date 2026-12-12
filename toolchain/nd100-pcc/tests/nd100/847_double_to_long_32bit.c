/* Bug #130: (long)double must yield the full 32-bit value, not a
 * sign-extended 16-bit dnz result. */
long v;
long w;
int i;

main()
{
	double d;

	d = 100000.0;
	v = (long)d;
	if (v != 100000L)
		return (4);
	d = -100000.0;
	w = (long)d;
	if (w != -100000L)
		return (5);
	d = 1000.0;
	i = (int)d;
	if (i != 1000)
		return (6);
	d = -1000.5;
	i = (int)d;
	if (i != -1000)
		return (7);
	return (3);
}
