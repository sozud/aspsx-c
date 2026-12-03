	.text
	.set	mips1
lab:	beql	$2,$3,lab
	bnel	$2,$3,lab
	blezl	$2,lab
	bgtzl	$2,lab
	bltzl	$2,lab
	bgezl	$2,lab
	bltzall	$2,lab
	bgezall	$2,lab
	bnezl	$2,lab
	ll	$2,0($3)
	sc	$2,0($3)
	ldc1	$f2,0($3)
	sdc1	$f2,0($3)
	sync
	teq	$2,$3
	tlbx
	tlbwx
	tlbp	x
	lwu	$2,0($3)
	ld	$2,0($3)
	sd	$2,0($3)
	ldl	$2,0($3)
	scd	$2,0($3)
	dadd	$2,$3,$4
	dmfc1	$2,$f2
	cache	1,0($2)
	eret
	ulwu	$2,0($3)
	uld	$2,0($3)
	usd	$2,0($3)
	movn	$2,$3,$4
	movf	$2,$3,1
	madd.s	$f0,$f2,$f4
	msub.s	$f0,$f2,$f4
	nmadd.s	$f0,$f2,$f4
	prefx	1,$2($3)
	pref	1,0($2)
	ldxc1	$f2,$3($4)
	recip.s	$f0,$f2
	mad	$2,$3
	madu	$2,$3
	.set	mips3
	rfe
	tlbp
	sqrt.s	$f0,$f2,$f4
	daddx	$2,$3
	dadx	$2,$3
	ddix	$2,$3
	dmux	$2,$3
	dsla	$2,$3,1
	dsll33	$2,$3,1
	dsrx	$2,$3,1
	dsra33	$2,$3,1
	dsrl33	$2,$3,1
	dsux	$2,$3,1
	dmfx	$2,$f2
	dmtx	$2,$f2
	dmfc1	5,$f2
	dmtc1	$2,6
	dsll32	$2,$3,$4
	dsll32	5,$3,1
	dsll32	$2,5,1
	dsll32	$2,$3,32
	cachx	1,0($2)
	cache	$2,0($3)
