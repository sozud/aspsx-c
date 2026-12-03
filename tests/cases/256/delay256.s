	.text
	.set	noreorder
	mflo	$2
	jr	$31
	mult	$3,$4
lab:	b	lab
	nop
	rem	$2,$3,$4
	b	lab
	ush	$2,0($3)
	b	lab
	usw	$2,0($3)
	b	lab
	ulh	$2,0($3)
	b	lab
	rol	$2,$3,4
	b	lab
	div	$2,$3,$4
	b	lab
	l.d	$f2,sym($4)
	b	lab
	l.d	$f2,0x12345($4)
	b	lab
	l.d	$f2,sym
	b	lab
	.set	mips3
	usd	$2,0($3)
	b	lab
	uld	$2,0($3)
	ctc1	$2,$31
	b	lab
	bc1t	lab
	nop
	.set	nomacro
	l.d	$f2,0x12345($4)
	uld	$2,0($3)
	usd	$2,0($3)
	.data
sym:	.word	0
