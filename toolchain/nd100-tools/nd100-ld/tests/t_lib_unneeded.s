# t_lib_unneeded.s - Selective library loading (unneeded member)
# Defines _unneeded_func. Should NOT be pulled in if not referenced.
.text
.globl _unneeded_func
_unneeded_func:
    halt
