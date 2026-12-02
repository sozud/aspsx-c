	.text
lab:	nop
1x:	nop
	.byte	-300
	.word	1<2
	.word	1>2
	.word	(1
	.ascii	"\8\9\z\q"
	.text,
	.data(
	.set	macXX
	.global	lab
	.half	0xFFFF
	.val	und+4
	.begin	lab*2 1
	.begin	lab 5 x
	.bend	lab*2 1
	.bend	lab 5 x
	.frame	$sp 8
	.include	'inc/x.s' 
	b	far
	.space	0x30000
far:	nop
	b	far
