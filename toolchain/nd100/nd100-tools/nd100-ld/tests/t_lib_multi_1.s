# t_lib_multi_1.s - Multi-member library (member 1)
# Defines _func1. References _func2 (defined in member 2)
# via literal pool, creating a REL_UNDEXT entry.
# Assemble with -u for the undefined _func2 reference.
.text
.globl _func1
.globl _func2
_func1:
    jpl i [.word _func2]
    jmp i [.word _func1_done]
_func1_done:
    halt
