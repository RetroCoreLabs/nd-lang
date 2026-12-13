# t_splitid_text_b.s - File B: text function + data with REL_TEXT pointer
# text_base will be 8 (after A's 8 words).
# _func_b at text offset 0 within this file -> absolute addr = 8.
# data[0] = .word _func_b has REL_TEXT relocation.
.text
.globl _func_b
_func_b:
    halt
    halt
.data
_ptr:
    .word _func_b
