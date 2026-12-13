#
# t_shbank_bank.s -- small "shared bank" providing functions + data
#
# Used by the --shared-bank tests.  Linked on its own at a high text
# VA; its exported symbols are then imported by consumer images via
# `nd100-ld --shared-bank <file.out>`.
#
	.text
	.globl _bank_func_a
_bank_func_a:
	saa	0x11
	exit

	.globl _bank_func_b
_bank_func_b:
	saa	0x22
	exit

	.globl _bank_func_c
_bank_func_c:
	saa	0x33
	exit

	.data
	.globl _bank_const
_bank_const:
	.word	0x4444

	.globl _bank_array
_bank_array:
	.word	0x0001
	.word	0x0002
	.word	0x0003
	.word	0x0004

	.bss
	.globl _bank_bss
_bank_bss:
	.space	8

	# A local (non-EXT) label -- must NOT be imported.
	.text
_bank_local:
	saa	0x99
	exit
