	.text
	.set	noreorder
lab:	b	lab
	rem	$2,$3,$4
	nop
	.set	nomacro
	rem	$2,$3,$4
	b	lab
	remu	$2,$3,$4
	nop
	ldxc1
	.set	mips4
	ldxc1
	movz.s	$f2,$f3
	movz.s	$f2,$f3,$4,$5
	trunc.w.s $f0,$f2,$3,$4
	abs.s	$f0,$f2,$4
	add.s	$f0
	c.eq.s	$f0
	add.x	$f0,$f2
	cvt.x.s	$f0,$f2
	floor.x.s $f0,$f2
	round.x.s $f0,$f2
	mul.s	$f0,5,$f2
	mul.s	$f0,$f2,5
	usd	$2,$3
	uld	$2,$3
	dmfc1	$2,6
	dmtc1	5,$f2
	movn	5,$3,$4
	movn	$2,5,$4
	movn.s	5,$f3,$4
	movn.s	$f2,5,$4
	c.eq.s	lab,$f2,$f4
	mad	$2,$3
	synx
	syncx
	.set	noat
	usd	$2,0($3)
	uld	$2,0($3)
	trunc.w.s $f0,$f2,$3
