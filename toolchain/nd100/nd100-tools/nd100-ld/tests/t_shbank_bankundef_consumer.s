#
# t_shbank_bankundef_consumer.s -- references both the DEFINED
# symbol from the bank (must resolve via --shared-bank) and the
# UNDEFINED one (must fail, proving the linker didn't blindly
# import UNDF|EXT bank entries as absolute).
#
	.text
	.globl start
start:
	jpl	i [.word _bank_well_defined ]
	jpl	i [.word _bank_stillundef ]
	exit
