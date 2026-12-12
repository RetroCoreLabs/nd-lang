# t_common_multi_a.s - Common symbol max-size test (part A)
# Declares _shared as a 4-word common.
.text
.globl start
.globl _shared
start:
    halt
.comm _shared, 4
