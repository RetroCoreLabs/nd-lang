# t_rel_data.s - Test REL_DATA relocation
# Text-section word holding the address of a data label.
# a_text=2. Assembler puts absolute addr (a_text + data_offset = 2).
# Linker applies delta = data_base - a_text.
# Default link: text[1] = 0x0002 (data_base=2, delta=0)
# With -D 0200: text[1] = 0x0080 (data_base=0x80, delta=0x7E)
.text
.globl start
start:
    halt
_ref:
    .word _mydata
.data
_mydata:
    .word 0x5678
