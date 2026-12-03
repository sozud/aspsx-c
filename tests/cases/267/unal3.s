	.set	mips3
	.text
	uld	$4,%lo(sym)($5)
	uld	$4,-0x8001($5)
	usd	$4,-0x8001($5)
	usd	$4,0x7FF9($5)
	usw	$4,%lo(sym)($5)
	usw	$4,-0x8001($5)
	ulh	$4,-0x8001($5)
	ulh	$4,0x7FFF($5)
	ush	$4,0x7FFF($5)
	ulw	$4,%lo(sym)
	swc2	$4,%lo(sym)($2)
	lwc2	$4,%lo(sym)($2)
	sdc1	$f4,%lo(sym)($2)
	.data
sym:	.word	0
