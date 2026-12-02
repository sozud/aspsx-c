	.data
	.word	(l2-l1)!2
	.byte	300
	.half	70000
	.text
	li	$2,l2-l1
l1:	nop
	nop
	nop
l2:	nop
