	.text
lab:	nop
	lbu	$1,0x12345
	lbu	$1,0x1234
	lbu	$1,-5
	sb	$1,0x12345
	.comm	cm,4
	.word	cm
	.word	.text
	.word	.data+4
	.word	lab-(und+und)
	.word	(und+und)-lab
	.word	(und+und)-4
	.word	(und+und)+4
