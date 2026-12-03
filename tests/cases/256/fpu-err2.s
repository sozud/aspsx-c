	.text
lab:	l.d	$f2,$3
	l.d	5,0($2)
	s.s	$f2,$3
	li.s
	li.x	$f2,1.0
	li.s$f2,1.0
	li.s	5,1.0
	li.s	$f2 1.0
	li.s	$f2,1.0x
	li.d	$2,1.0x
	trunc.w.s $f0
	trunc.w.s $f0,$f2
	trunc.w.s $f0,5
	trunc.w.s $f0,$f2,$f4
	trunc.x.s $f0,$f2,$3
	trunc.l.s $f0,$f2,$3
	trunc.w.w $f0,$f2,$3
	trunx.w.s $f0,$f2,$3
	ceix.w.s $f0,$f2,$3
	ceilu.l.s $f0,$f2,$3
	flox.w.s $f0,$f2,$3
	floo.w.s $f0,$f2,$3
	rounx.w.s $f0,$f2,$3
	bc4f	lab
	bc1x	lab
	bc1f	$2
	bc1f	1,lab
	bc1fl	lab
	mul.x	$f0,$f2
	mul.s	$f0,5
	mul.s	$f0,$f2,$f4,$f6
	div.s	5,$f2
	sub.s	$f0,$f2,lab
	neg.d	$f0,lab
	mov.s	lab
	sqrt.s	$f0,$f2
	mov.	$f0,$f2
	.set	noat
	l.d	$f2,sym
	l.d	$f2,0x123456($3)
	l.d	$f2,sym($3)
	li.d	$f2,1.5
	trunc.w.s $f0,$f2,$3
	lwc1	$f2,sym
	lwc1	$f2,0x12345($3)
	lwc1	$f2,sym($3)
	.set	at
	.set	noreorder
	b	lab
	bc1f	lab
	.set	nomacro
	l.d	$f2,sym
	trunc.w.s $f0,$f2,$3
	.data
sym:	.word	0
