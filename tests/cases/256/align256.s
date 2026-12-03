	.text
	.set	mips4
lab:	.byte	1
	l.s	$f2,0($3)
	.byte	1
	l.d	$f2,0($3)
	.byte	1
	mul.s	$f2,$f4
	.byte	1
	usd	$2,0($3)
	.byte	1
	uld	$2,0($3)
	.byte	1
	dmfc1	$2,$f2
	.byte	1
	dmtc1	$2,$f2
	.byte	1
	ldxc1	$f2,$3($4)
	.byte	1
	sdxc1	$f2,$3($4)
	.byte	1
	madd.s	$f0,$f2,$f4
	.byte	1
	movf	$2,$3,1
	.byte	1
	movf.s	$f2,$f3,1
	.byte	1
	trunc.w.s $f0,$f2
	.byte	1
	cache	1,0($2)
	.byte	1
	dsll32	$2,$3,1
	.byte	1
	abs.s	$f2
	.byte	1
	bc1f	lab
	.byte	1
	add.s	$f0,$f2
	.byte	1
	prefx	1,$2($3)
	.byte	1
	teq	$2,$3
	.byte	1
	c.eq.s	$f2,$f4
	.byte	1
	movn	$2,$3,$4
	.byte	1
	movn.s	$f2,$f3,$4
	.byte	1
	sync
	.byte	1
	eret
	sync	x
	eret	x
	.set	mips1
	.byte	1
	c.eq.s	$f2,$f4
	.byte	1
	trunc.w.s $f0,$f2,$3
	.rdata
	.byte	1
	.text
	li.s	$f2,1.0
	li.d	$f2,2.0
