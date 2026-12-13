# t_lib_undef.s - Main program for -u force undefined test
# Does NOT reference _forced_sym. The -u flag should force it undefined,
# pulling the library member that defines it.
.text
.globl start
start:
    halt
