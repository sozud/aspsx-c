	.set	mips3
	.text
f:	dabs	$4,1
	dabs	$4,$5,$6
	dabx	$4,$5
	drem	$4,$5
	drem	$4,$5,7
	drem	1,$5,$6
	drex	$4,$5,$6
	dlax	$5,g
	.set	noreorder
	b	f
	drem	$4,$5,$6
	b	f
	dla	$4,g
	.set	reorder
	.set	noat
	drem	$4,$5,$6
	dabs	1,$5
	drem	$4,1,$6
	drem	$4,$5,1
