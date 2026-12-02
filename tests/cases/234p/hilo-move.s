	.text
	.set	noreorder
back:	nop
	mflo	$6
	bgez	$4,back
	mult	$2,$3
	mflo	$6
	bne	$4,$5,back
	mult	$2,$3
	mfhi	$6
	beq	$4,$5,fwd
	div	$2,$3
fwd:	nop
