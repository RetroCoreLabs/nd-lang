# t_rel_8bit.s - Test REL_8 (8-bit displacement)
# Memory reference instruction with 8-bit displacement field.
# After linking, the instruction word should be the same regardless of -T.
# The .word start at the end has a REL_TEXT reloc that SHOULD change with -T.
.text
.globl start
start:
    lda ,b myvar
    halt
myvar:
    .word start
