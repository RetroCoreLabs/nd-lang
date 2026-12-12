# t_endsyms.s - Test linker boundary symbols (_etext, _edata, _end)
# text = 2 words, data = 1 word, no BSS
.text
.globl start
start:
	.word 0xC080
	.word 0
.data
	.word 0x1234
