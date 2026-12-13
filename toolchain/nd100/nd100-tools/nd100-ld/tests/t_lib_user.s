# t_lib_user.s - Selective library loading caller
# Only references _needed_func, not _unneeded_func.
# Uses literal pool for cross-file reference.
# Assemble with -u for undefined _needed_func.
.text
.globl start
.globl _needed_func
start:
    jpl i [.word _needed_func]
    jmp i [.word done]
done:
    halt
