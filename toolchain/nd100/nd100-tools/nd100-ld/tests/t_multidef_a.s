# t_multidef_a.s - Multiply defined symbol test (part A)
# Defines _duplicate. When linked with t_multidef_b.s, should error.
.text
.globl start
.globl _duplicate
start:
    halt
_duplicate:
    halt
