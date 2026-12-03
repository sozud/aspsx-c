	.set	mips3
	.text
	dsub	$4,$5,7
	dsubu	$4,$5,7
	dsub	$4,$5,-7
	dsub	$4,$5,0x8000
	dsub	$4,$5,0x12345
	dsub	$4,$5,sym
	dsubu	$4,$5,sym
	dsub	$4,7
	dsub	$4,$5,$6
	dsubi	$4,$5,7
	sub	$4,$5,7
