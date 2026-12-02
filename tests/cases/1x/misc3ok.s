	.text
1:	nop
1:	nop
1:	nop
1:	nop
1:	nop
1:	nop
1:	nop
1:	nop
1:	nop
1:	nop
1:	nop
1:	nop
	b	1b
	b	1f
1:	nop
	.byte	bneg
	.byte	bbig
	li	$1,0xFFFF1234
	li	$1,0x10000
	li	$1,-5
	sll	$1,$2,0
	sll	$1,$2,31
	.word	one<<z0,one>>z0,one<<w32,one>>w32,one/h1,one%h1
	.half	hpos
z0	=	0
w32	=	32
h1	=	0x10000
one	=	1
bneg	=	-200
bbig	=	0x10000
hpos	=	0xFFFF
