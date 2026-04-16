#
# t_shbank_bankundef_consumer_ok.s -- same as t_shbank_bankundef_consumer
# but also DEFINES _bank_stillundef locally.  Proves that when the
# consumer supplies the symbol, the link succeeds and the bank's
# well-defined symbol still resolves to the bank's absolute address.
#
	.text
	.globl start
start:
	jpl	i [.word _bank_well_defined ]
	jpl	i [.word _bank_stillundef ]
	exit

	.globl _bank_stillundef
_bank_stillundef:
	saa	0x77
	exit
