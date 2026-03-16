# t_lib_comm_provider.s - library member providing .comm symbol
# Only definition of _commvar is via .comm (tentative)
	.text
	.globl _comm_helper
_comm_helper:
	halt
	.comm _commvar,01
