	.set	mips3
	.text
	addiu	$4,$5,0x12345
	subiu	$4,$5,0x12345
	ori	$4,$5,0x12345
	xori	$4,$5,0x12345
	daddiu	$4,$5,0x12345
	dsubiu	$4,$5,0x12345
	addi	$4,$5,0x12345
	subi	$4,$5,0x12345
	daddi	$4,$5,0x12345
	dsubi	$4,$5,0x12345
	andi	$4,$5,0x12345
	addiu	$4,0x12345
	ori	$4,$5,0xFFFF
	addiu	$4,$5,-0x8001
	la	$4,0x12345($5)
	la	$4,4($5)
	ori	$4,$5,sym
	addu	$4,$5,0x12345
	or	$4,$5,0x12345
	j	$31
	.data
sym:	.word	0
