# t_lib_rescan_cross_main.s - main for cross-archive rescan test
# References _alpha (in liba) which references _beta (in libb)
# which references _gamma (in liba, earlier member)
	.text
	.globl start
	.globl _alpha
start:
	jmp [.word _alpha]
	halt
