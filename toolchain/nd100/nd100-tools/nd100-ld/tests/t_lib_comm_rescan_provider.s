# t_lib_comm_rescan_provider.s - library member with .comm for rescan test
# Provides _comm_storage via .comm (tentative definition)
	.text
	.globl _comm_noop
_comm_noop:
	halt
	.comm _comm_storage,01
