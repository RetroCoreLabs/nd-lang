# t_lib_comm_rescan_caller.s - caller object for rescan+comm test
# Defines _do_login, references _comm_storage (a .comm in library)
	.text
	.globl _do_login
	.globl _comm_storage
_do_login:
	lda [.word _comm_storage]
	halt
