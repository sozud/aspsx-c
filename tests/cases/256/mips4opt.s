# options: -G0 -mips4
	.text
lab:	movn	$2,$3,$4
	c.eq.s	$f2,$f4
	bc1t	lab
	.set	mips1
	c.eq.s	$f2,$f4
	bc1t	lab
	.set	mips0
	movz	$2,$3,$4
	.set	mips3
	dadd	$2,$3,$4
