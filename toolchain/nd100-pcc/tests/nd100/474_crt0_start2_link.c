/* Regression: crt0_helper.c function must be start2() not _start2()
 * so PCC generates _start2 symbol matching crt0.s reference.
 * If the symbol mismatches, the linker can't resolve _start2.
 * This test validates the full crt0 -> start2 -> main -> exit chain.
 */

main()
{
	return 0;
}
