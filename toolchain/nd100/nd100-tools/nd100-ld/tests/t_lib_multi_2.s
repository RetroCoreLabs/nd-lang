# t_lib_multi_2.s - Multi-member library (member 2)
# Defines _func2. Pulled in transitively when _func1 is loaded.
.text
.globl _func2
_func2:
    halt
