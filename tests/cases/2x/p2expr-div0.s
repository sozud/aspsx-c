	.data
	.word	(l2-l1)/0
	.word	(l2-l1)%0
	.byte	(l2-l1)*40
	.half	(l2-l1)*10000
	.text
l1:	nop
	nop
	nop
l2:	nop
