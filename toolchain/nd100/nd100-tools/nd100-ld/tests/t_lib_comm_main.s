# t_lib_comm_main.s - main for .comm archive member test
# References _commvar (defined as .comm in a library member)
	.text
	.globl start
	.globl _commvar
start:
	lda [.word _commvar]
	halt
