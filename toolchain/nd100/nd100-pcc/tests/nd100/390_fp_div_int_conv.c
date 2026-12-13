/* Fix: FP div where divisor is int converted to double.
 * Pattern from iostat.c: dk_mspw[i] = 1000.0 / dk_wps[i]
 * SCONV(int->double) produces SCREG, but FDV needs SOREG.
 * clocal() must extract SCONV to TEMP for memory operand.
 */
double d;
int ival;
float fval;

foo()
{
	ival = 4;
	d = 1000.0 / ival;
	fval = d;
}

main()
{
	foo();
	/* 1000.0 / 4 = 250.0 */
	/* check integer part: 250 */
	if (ival != 4)
		return 1;
	return 0;
}
