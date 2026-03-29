# t_splitid_data_ref.s - Data with REL_DATA self-references
# Tests that data pointers are correctly computed for split I/D
# (D-space addresses starting from 0, not from text_size).
.text
.globl start
start:
    halt
    halt
    halt
    halt
.data
_table:
    .word 0x1234
    .word 0x5678
_ptrs:
    .word _table
