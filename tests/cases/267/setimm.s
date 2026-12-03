	.text
g:	slti	$4,$5,-5
	sltiu	$4,$5,0xFFFF
	sltiu	$4,$5,-1
	sltu	$4,$5,0x8000
	slt	$4,$5,0xFFFF
	sge	$4,$5,-3
	sgeu	$4,$5,0xFFFF
	sle	$4,$5,-3
	sleu	$4,$5,0xFFFF
	sgt	$4,$5,-3
	seq	$4,$5,-3
	sne	$4,$5,0xFFFF
	seq	$4,$5,5
	bgt	$4,-5,g
	bge	$4,-5,g
	blt	$4,-5,g
	ble	$4,-5,g
	bgtu	$4,0xFFFF,g
	bltu	$4,0x8000,g
	blt	$4,0xFFFF,g
	j	$31
