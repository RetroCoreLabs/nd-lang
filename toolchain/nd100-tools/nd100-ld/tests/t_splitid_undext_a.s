# t_splitid_undext_a.s - Provides start + external functions for UNDEXT test
# _ext1 at offset 4, _ext2 at offset 101.
.text
.globl start
.globl _ext1
.globl _ext2
start:
    halt
    halt
    halt
    halt
_ext1:
    halt
    halt
.space 95
_ext2:
    halt
    halt
