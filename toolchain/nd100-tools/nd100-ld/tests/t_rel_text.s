# t_rel_text.s - Test REL_TEXT relocation
# Text-section word holding the address of a text label.
# After default link: text[2] = 0x0001 (target at text offset 1)
# After -T 0100: text[2] = 0x0041 (0x40 + 1)
.text
.globl start
start:
    halt
_target:
    halt
_ref:
    .word _target
