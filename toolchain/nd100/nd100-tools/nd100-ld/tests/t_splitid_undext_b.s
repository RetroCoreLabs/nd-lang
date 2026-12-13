# t_splitid_undext_b.s - Data with UNDEXT function pointers
# References _ext1 and _ext2 defined in file A.
# After linking: data[0] = _ext1 addr, data[1] = _ext2 addr.
.text
.globl _ext1
.globl _ext2
_localfn:
    halt
.data
_functab:
    .word _ext1
    .word _ext2
