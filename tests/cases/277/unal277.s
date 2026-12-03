	.set	mips3
	.text
u:	ulw	$5,4($5)
	uld	$5,8($5)
	usw	$4,0($4)
	usd	$4,0($4)
	lw	$5,0($6)
	uld	$4,8($5)
	lw	$5,0($6)
	usd	$4,8($5)
	lw	$4,0($6)
	usd	$4,8($5)
	uld	$4,0x12345($5)
	usd	$4,0x12345($5)
	uld	$4,sym
	usd	$4,sym
	ulw	$4,%lo(sym+4)($5)
	usw	$4,%lo(sym)($5)
	.set	noreorder
	ulw	$4,0x12345($5)
	lw	$4,0($6)
	nop
	.data
sym:	.word	0
