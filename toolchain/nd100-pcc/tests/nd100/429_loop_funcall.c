/* Bug 025: Loop calling external function stops after 3 iterations.
 * Pattern from kernel: for (vpn = 0; vpn < 7; vpn++) setpte(...);
 * The function is only called 3 times instead of 7.
 * May be related to cptr_add normalization changes.
 */
int call_count;
int call_args[7];

setpte(mode, vpn, flags, addr)
int mode, vpn, flags, addr;
{
	call_args[call_count] = vpn;
	call_count = call_count + 1;
}

main()
{
	int vpn;
	int base;

	call_count = 0;
	base = 100;

	for (vpn = 0; vpn < 7; vpn++)
		setpte(1, vpn, 0xe000, base + vpn);

	if (call_count != 7) return call_count;

	if (call_args[0] != 0) return 10;
	if (call_args[3] != 3) return 13;
	if (call_args[6] != 6) return 16;

	return 0;
}
