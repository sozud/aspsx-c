	.set	mips3
	.text
f:	dabs	$4,$5
	dabs	$6
	dabs	$6,$6
	drem	$4,$5,$6
	dremu	$4,$5,$6
	dla	$4,g
	dla	$5,g+8
	dla	$5,4($6)
	dla	$5,0x12345
	lw	$5,0($4)
	dabs	$4,$5
	lw	$6,0($4)
	drem	$4,$5,$6
	.set	noreorder
	b	f
	dabs	$4,$5
	dla	$4,g
	.set	reorder
	.set	noat
	dabs	$4,$5
	.set	at
	.set	nomacro
	dabs	$4,$5
	drem	$4,$5,$6
	.set	macro
	j	$31
	.data
g:	.word	1
	.data
	.byte	1
	.text
	.byte	1
	dabs	$4,$5
	.byte	1
	drem	$4,$5,$6
	.byte	1
	dla	$4,g
