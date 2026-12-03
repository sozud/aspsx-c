	.set	mips3
	.text
	div	$4,$5,sym
	div	$4,$5,4($6)
	div	$0,$5,7
	rem	$4,$5,7
	remu	$4,$5,7
	drem	$4,$5,7
	.set	noat
	div	$4,$5,7
	div	$4,$5,$6
