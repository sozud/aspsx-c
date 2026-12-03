# options: -G0 -mcpu=r4000 -mfp32
	.text
lab:	dadd	$2,$3,$4
	ld	$2,0($3)
	lw	$2,0($3)
	addu	$3,$2,$2
	cvt.l.d	$f0,$f2
	.set	mips0
	lw	$2,0($3)
	addu	$3,$2,$2
	.set	mips2
	beql	$2,$3,lab
	.set	mips4
	movn	$2,$3,$4
