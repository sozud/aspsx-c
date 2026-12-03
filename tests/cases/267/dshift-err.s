	.set	mips3
	.text
	dsll	$4,$5,4($6)
	dsll	$4,$5,-1
	dsrl	$4,$5,64
	dsra	$4,$5,0x100000020
