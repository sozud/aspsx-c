	.set	mips3
	.text
u:	ulw	$4,0x7FFC($5)
	ulw	$4,0x7FFD($5)
	ulw	$4,-0x8000($5)
	ulw	$4,-0x8001($5)
	ulh	$4,0x7FFE($5)
	ulhu	$4,0x7FFF($5)
	ush	$4,-0x8001($5)
	uld	$4,0x7FF8($5)
	uld	$4,0x7FF9($5)
	usd	$4,%lo(sym)($5)
	ulw	$4,4
	ulw	$4,0x12345
	ulw	$4,sym($5)
	ulw	$4,0x12345($0)
	ulwu	$4,0x7FFC($5)
	ulwu	$4,0x12345($5)
	lw	$4,0($6)
	usw	$4,4($5)
	lw	$4,0($6)
	usw	$4,0x12345($5)
	lw	$4,0($6)
	ush	$4,2($5)
	lw	$4,0($6)
	ush	$4,0x12345($5)
	lw	$5,0($6)
	ulw	$4,0x12345($5)
	lw	$5,0($6)
	ulh	$4,%lo(sym)($5)
	ush	$4,%lo(sym+1)($5)
	usw	$4,sym
	j	$31
	.data
sym:	.word	0
