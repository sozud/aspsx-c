	.text
lab:	nop
	.ctoq
	.dtoq
	.skix
	.titlx
	.secx
	.sectiox
	.section lab
	.elsx
	.endix
	lcox	$2,0($3)
	scox	$2,0($3)
	scop4	$2,0($3)
	lix	$2,1
	li.s
	li.sx	$f0,1.0
	li.s	$2 1.0
	li.s	$2,1.0 x
	.extern	e1,4 x
	.equ	q1,1 x
	.fill	1 x
	.if	1 x
	.endif
	.stabs	x
	.text
	.byte	1
	scop2	$2,4($3)
	.byte	1
	lcop2	$2,4($3)
	.byte	1
	rol	$2,$3,4
	.byte	1
	ulw	$2,0($3)
	rol	$2,4($3),1
	rol	$2,$3,4($4)
	rol	$2,($3),$4
	.float	1e5x
	.float	1e+5
	rol	4,$3,1
	rol	4($2),$3,1
	li.d	$2,1.0 x
	li.x	$2,1
