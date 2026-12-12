# t_origin.s - Test -T and -D address assignment
# Text-section word with REL_TEXT for testing -T effects.
# Also has a data section for -D testing.
.text
.globl start
start:
    halt
_ref:
    .word start
.data
    .word 0x5678
