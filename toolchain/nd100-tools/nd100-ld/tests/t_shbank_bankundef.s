#
# t_shbank_bankundef.s -- a "shared bank" that itself has an UNDF|EXT
# symbol.  When imported via --shared-bank, the linker must NOT
# treat undefined entries in the bank as if they were defined.
#
# Linked with -r (relocatable) so the UNDF|EXT stays present in
# the output.  Consumer must fail to resolve _bank_stillundef unless
# it provides the symbol itself.
#
	.text
	.globl _bank_well_defined
_bank_well_defined:
	jpl	i [.word _bank_stillundef ]
	exit

	# Reference-only; never defined here.  Keeps the symbol as
	# UNDF|EXT in the -r output so the bank file carries an
	# undefined external that --shared-bank must skip.
	.globl _bank_stillundef
