	.text
	j	%hi(sym)
	nop
	.data
sym:	.word	%lo(sym)
	.half	%hi(sym)
