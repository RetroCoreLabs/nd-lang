/* Verify charptr increment does NOT use MIN instruction.
 * MIN has a hidden skip-if-zero: it skips the next
 * instruction if the incremented value wraps to 0.
 * The compiler should use ldt/ldx/rinc/stt/stx instead.
 *
 * This test exercises the exact pattern from _flsbuf:
 * iop->_ptr++ where _ptr is a struct char* member.
 *
 * Previously used MIN on the byte offset word, which
 * could skip the next instruction if byte_offset was
 * 0xFFFF (wraps to 0).
 */
struct iobuf {
	int cnt;
	char *ptr;
	int flag;
};

int test_struct_charptr_inc()
{
	struct iobuf io;
	char buf[10];
	char *p;

	p = buf;
	p[0] = 65;
	p[1] = 66;
	p[2] = 67;
	p[3] = 0;

	io.ptr = buf;
	io.cnt = 3;
	io.flag = 0;

	while (io.cnt > 0) {
		io.flag = io.flag + *io.ptr;
		io.ptr = io.ptr + 1;
		io.cnt = io.cnt - 1;
	}

	if (io.flag != 198) return 1;
	return 0;
}

main()
{
	return test_struct_charptr_inc();
}
