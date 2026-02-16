# t_reloc_round_b.s - Round-trip relocation test (part B)
# Defines _func_b and has a data word.
.text
.globl _func_b
_func_b:
    halt
.data
    .word 0x5678
