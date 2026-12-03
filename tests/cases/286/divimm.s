	.set	mips3
	.text
	div	$4,$5,7
	divu	$4,$5,7
	ddiv	$4,$5,7
	ddivu	$4,$5,7
	div	$4,$5,0
	div	$4,$5,-1
	div	$4,$5,0x12345
	div	$0,$5,$6
	divu	$0,$5,$6
	ddiv	$0,$5,$6
	div	$4,$5,$at
	divu	$4,$5,$at
	rem	$4,$5,$at
	drem	$4,$5,$at
	ddiv	$4,$5,$6
	ddivu	$4,$5,$6
	drem	$4,$5,$6
	dremu	$4,$5,$6
	div	$4,$5
	div	$4,$5,$6
	lw	$5,0($6)
	div	$4,$5,7
	.set	noreorder
	b	1f
	div	$4,$5,7
1:	b	2f
	div	$0,$5,$6
2:	.set	reorder
	.set	noat
	.set	at
	.set	nomacro
	div	$4,$5,7
	div	$4,$5,$6
	.set	macro
	mflo	$2
	div	$4,$5,7
