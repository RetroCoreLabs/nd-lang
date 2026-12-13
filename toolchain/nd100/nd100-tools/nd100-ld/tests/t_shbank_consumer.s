#
# t_shbank_consumer.s -- calls into the shared bank
#
# References both text and data symbols from the bank.  When linked
# with --shared-bank, the linker must resolve these references to the
# bank's absolute addresses WITHOUT including the bank's text/data
# bytes in the consumer's output.
#
	.text
	.globl start
start:
	jpl	i [.word _bank_func_a ]
	jpl	i [.word _bank_func_b ]
	jpl	i [.word _bank_func_c ]
	lda	i [.word _bank_const ]
	lda	i [.word _bank_array ]
	lda	i [.word _bank_bss ]
	saa	0
	exit
