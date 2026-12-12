# t_endsyms_ref.s - Reference _end as an external symbol
.text
.globl start
.globl _end
start:
	lda [.word _end]
	jmp i [.word done]
done:
	halt
