	.set	mips3
	.text
h:
	dsll	$4,$5,40
	dsll	$4,$5,4
	dsrl	$4,$5,33
	dsra	$4,$5,35
	dsll	$4,$5
	dsll	$4,$5,64
	daddiu	$4,$5,$6
	dsubiu	$4,$5,$6
	ld	$4,0($5)
	j	$31
