	.data
d0:	.word	0
	.word	(l2-l1)*3
	.word	(l2-l1)/3
	.word	(l2-l1)%3
	.word	(l2-l1)<<4
	.word	(l2-l1)>>1
	.word	(l2-l1)&6
	.word	(l2-l1)|9
	.word	(l2-l1)^5
	.word	~(l2-l1)
	.word	-(l2-l1)
	.word	(l1-l2)/3
	.word	(l1-l2)%3
	.word	(l1-l2)>>1
	.word	0x80000000/(l2-l1)
	.byte	l2-l1
	.byte	-(l2-l1)
	.half	l2-l1
	.half	(l2-l1)*1000
	.half	-(l2-l1)*1000
	.byte	l1
	.half	l1
	.word	l1+4
	.word	l1-d0
	.word	l2-d0
	.word	ext1
	.word	ext1+8
	.half	ext1
	.text
	addiu	$2,$3,l2-l1
	ori	$2,$3,(l2-l1)*0x1000
	sll	$2,$3,l2-l1
	lui	$2,l2-l1
l1:	nop
	nop
	nop
l2:	nop
