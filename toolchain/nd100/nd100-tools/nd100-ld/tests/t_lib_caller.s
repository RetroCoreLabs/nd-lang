# t_lib_caller.s - Multi-member library caller
# References _func1 defined in library member 1 via literal pool.
# Assemble with -u for undefined _func1 reference.
.text
.globl start
.globl _func1
start:
    jpl i [.word _func1]
    jmp i [.word done]
done:
    halt
