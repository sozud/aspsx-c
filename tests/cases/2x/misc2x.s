	.text
	.extern	ex2,4
	mflo	$2
	mult	$6,$7
	mfhi	$2
	addu	$3,$4,$5
	div	$6,$7
	mflo	$2
	lw	$3,4($4)
	multu	$6,$7
	.word	0x10<<1
	.word	ex2
	.file	1 x\y.c
	.data
ex2:	.word	0
	.word	ex2
a.b:	.word	1
a$b:	.word	2
