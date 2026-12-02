	=	5
a1	=	5
a1	=	6
a2:	=	$4
a3	=	und
a4	=	5 6
a5	=	$4+1
lab:	nop
lab:	nop
lab	nop
lab2	.word	1
	addu	a2,a2,a2
	lw	a2,0(a2)
a2:	nop
	.word	a1+a2
