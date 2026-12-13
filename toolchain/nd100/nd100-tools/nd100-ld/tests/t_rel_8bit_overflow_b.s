# t_rel_8bit_overflow_b.s - Define _bigsym past 8-bit range
.text
.globl start
.globl _bigsym
start:
.space 256
_bigsym:
    halt
