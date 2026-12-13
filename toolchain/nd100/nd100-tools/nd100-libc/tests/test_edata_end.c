/*
 * test_edata_end.c - Verify linker boundary symbols exist and are ordered
 *
 * crt0.s depends on _edata and _end to zero BSS.
 * The linker emits these as N_ABS|N_EXT symbols.
 * _edata marks first word past data, _end marks first word past BSS.
 * _edata <= _end must hold (BSS size >= 0).
 */

int puts();

extern int edata;
extern int end;

int
main()
{
	unsigned ed;
	unsigned en;

	ed = (unsigned)&edata;
	en = (unsigned)&end;

	if (ed > en) {
		puts("FAIL: edata > end");
		return 1;
	}

	puts("PASS: edata_end");
	return 0;
}
