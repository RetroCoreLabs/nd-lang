# t_common_multi_b.s - Common symbol max-size test (part B)
# Declares _shared as an 8-word common (larger than part A).
# Linker should allocate max(4, 8) = 8 words.
.text
.globl _shared
.comm _shared, 8
