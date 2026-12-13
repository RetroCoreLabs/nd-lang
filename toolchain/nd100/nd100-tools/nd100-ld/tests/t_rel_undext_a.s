# t_rel_undext_a.s - Test REL_UNDEXT via literal pool (part A)
# References _external which is defined in t_rel_undext_b.s.
# Uses literal pool [.word _external] which emits a REL_UNDEXT
# relocation in the text section.
# Assemble with -u flag.
.text
.globl start
.globl _external
start:
    jpl i [.word _external]
    jmp i [.word done]
done:
    halt
