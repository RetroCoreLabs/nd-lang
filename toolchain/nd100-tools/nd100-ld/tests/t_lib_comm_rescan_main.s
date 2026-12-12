# t_lib_comm_rescan_main.s - main for rescan+comm combined test
# Defines start, references _do_login (in later .o that refs .comm in lib)
	.text
	.globl start
	.globl _do_login
start:
	jmp [.word _do_login]
	halt
