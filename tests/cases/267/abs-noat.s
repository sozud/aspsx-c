	.text
	.set	noat
	abs	$4,$5
	abs	$4
	neg	$4,$5
	ulw	$4,0($5)
	.set	at
	j	$31
