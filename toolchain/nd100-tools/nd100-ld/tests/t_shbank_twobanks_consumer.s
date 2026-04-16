#
# t_shbank_twobanks_consumer.s -- calls symbols from TWO different
# shared banks at two different base VAs.  Tests that multiple
# --shared-bank options coexist correctly.
#
	.text
	.globl start
start:
	jpl	i [.word _bank_func_a ]   # from first bank (at VA 060000)
	jpl	i [.word _bank_a_hello ]  # from second bank (at VA 070000)
	exit
