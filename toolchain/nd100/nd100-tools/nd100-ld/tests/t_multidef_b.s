# t_multidef_b.s - Multiply defined symbol test (part B)
# Also defines _duplicate. Should cause "multiply defined" error.
.text
.globl _duplicate
_duplicate:
    halt
