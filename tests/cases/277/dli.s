	.set	mips3
	.text
f:	dli	$4,0x12345678
	dli	$5,5
	dli	$5,-5
	dli	$6,0x8000
	dli	$7,sym
	dli	$7,5($2)
	dlix	$4,1
	dli	$4
	.set	mips1
	dli	$4,1
	.set	mips4
	dli	$4,1
