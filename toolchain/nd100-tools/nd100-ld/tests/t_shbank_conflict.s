#
# t_shbank_conflict.s -- defines _bank_func_a locally; when linked
# with a --shared-bank that ALSO defines _bank_func_a, the linker
# must reject this as multiply-defined.
#
	.text
	.globl start
start:
	saa	0
	exit

	.globl _bank_func_a
_bank_func_a:
	saa	0x88
	exit
