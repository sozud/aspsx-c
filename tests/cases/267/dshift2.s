	.set	mips3
	.text
	dsll	$4,$5,32
	dsrl	$4,$5,63
	dsra	$4,$5,31
	dsra	$4,$5,0
	dsll	$4,$5,sym
	dsrl	$4,40
	dsra	$4,$5,$6
	lw	$5,0($4)
	dsll	$4,$5,33
	dsrl32	$4,$5,1
	j	$31
	.data
sym:	.word	0
