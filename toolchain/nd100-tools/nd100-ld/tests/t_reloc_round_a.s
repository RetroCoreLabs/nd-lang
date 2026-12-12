# t_reloc_round_a.s - Round-trip relocation test (part A)
# Cross-references _func_b from part B via literal pool.
# Assemble with -u for undefined _func_b.
.text
.globl start
.globl _func_b
start:
    jpl i [.word _func_b]
    jmp i [.word done]
done:
    halt
