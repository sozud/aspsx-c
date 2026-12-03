	.text
	.set	mips3
lab:	dadd	$2,$3,$4
	dadd	$2,$3
	daddu	$2,$3,$4
	daddi	$2,$3,5
	daddiu	$2,$3,-5
	dadd	$2,$3,0x12345
	dsub	$2,$3,$4
	dsubu	$2,$3,$4
	dsub	$2,$3,5
	dsubi	$2,$3,5
	dsubiu	$2,$3,5
	ddiv	$2,$3
	ddivu	$2,$3
	ddiv	$2,$3,$4
	ddivu	$2,$3,$4
	dmult	$2,$3
	dmultu	$2,$3
	dsll	$2,$3,4
	dsll	$2,4
	dsllv	$2,$3,$4
	dsll32	$2,$3,4
	dsll32	$2,sym
	dsrl	$2,$3,4
	dsrlv	$2,$3,$4
	dsrl32	$2,$3,4
	dsra	$2,$3,4
	dsrav	$2,$3,$4
	dsra32	$2,$3,31
	dmfc1	$2,$f3
	dmtc1	$2,$f3
	lw	$2,0($3)
	dmtc1	$2,$f3
	ld	$2,0($3)
	sd	$2,0($3)
	ld	$2,sym
	sd	$2,sym
	lwu	$2,4($3)
	lwu	$2,sym
	ldl	$2,0($3)
	ldr	$2,7($3)
	sdl	$2,0($3)
	sdr	$2,7($3)
	lld	$2,0($3)
	scd	$2,0($3)
	cache	5,8($3)
	cache	0x23,-4($3)
	eret
	cvt.l.s	$f0,$f2
	cvt.l.d	$f0,$f2
	cvt.s.l	$f0,$f2
	cvt.d.l	$f0,$f2
	trunc.w.s $f0,$f2
	trunc.w.d $f0
	trunc.l.s $f0,$f2
	round.l.d $f0,$f2,$3
	ceil.l.s $f0,$f2
	floor.l.d $f0,$f2
	truncu.w.s $f0,$f2,$3
	roundu.l.s $f0,$3
	ulwu	$2,0($3)
	ulwu	$2,sym
	ulw	$2,0($3)
	uld	$2,0($3)
	uld	$2,sym
	usd	$2,0($3)
	usd	$2,sym
	tlbr
	tlbwi
	tlbwr
	teq	$2,$3
	.data
sym:	.word	0
