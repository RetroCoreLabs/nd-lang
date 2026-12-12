# t_rel_undext_b.s - Test REL_UNDEXT (part B)
# Defines _external referenced by t_rel_undext_a.s.
.text
.globl _external
_external:
    halt
