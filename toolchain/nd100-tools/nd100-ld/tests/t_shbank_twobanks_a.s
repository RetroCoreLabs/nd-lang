#
# t_shbank_twobanks_a.s -- second shared bank, at a different VA.
# Used to test that multiple --shared-bank options work together.
#
	.text
	.globl _bank_a_hello
_bank_a_hello:
	saa	0x55
	exit
