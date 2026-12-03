	.set	noreorder
	.text
f:	lw	$2,x
	mfhi	$3
	jr	$31
	mult	$4,$5
	lw	$2,x
	mflo	$3
	jalr	$4
	div	$4,$5
	lw	$2,x
	mfhi	$3
	jalr	$5,$4
	mult	$4,$5
	lw	$2,x
	mfhi	$3
	j	$4
	mult	$4,$5
	lw	$2,x
	mfhi	$3
	jal	$4
	mult	$4,$5
	lw	$2,x
	mfhi	$3
	beq	$2,$3,f
	mult	$4,$5
	.set	reorder
	lw	$2,x
	jr	$31
	.set	noreorder
	mfhi	$3
	mult	$4,$5
	.data
x:	.word	0
