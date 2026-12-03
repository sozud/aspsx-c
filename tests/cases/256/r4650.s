# options: -G0 -m4650
	.text
lab:	mul	$2,$3,$4
	mad	$2,$3
	madu	$2,$3
	mfhi	$2
	mult	$3,$4
	mflo	$2
	mulo	$2,$3,$4
	mulou	$2,$3,$4
	div	$2,$3,$4
	trunc.w.s $f0,$f2
	cvt.l.s	$f0,$f2
	ld	$2,0($3)
	tlbp
	lw	$2,0($3)
	addu	$3,$2,$2
