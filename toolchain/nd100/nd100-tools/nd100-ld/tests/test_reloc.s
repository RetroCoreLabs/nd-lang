	.text
	.globl start
	.globl _reloc_text_ref
	.globl _reloc_data_ref

# Test REL_TEXT: reference to a text label
start:
	lda ,b 0
	jmp i [.word _reloc_text_ref]

_reloc_text_ref:
	halt

	.data

# Test REL_DATA: a data word holding a text address
_reloc_data_ref:
	.word _reloc_text_ref
