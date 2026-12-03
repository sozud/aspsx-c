	.text
u:
	ulw	$4,4($5)
	ulw	$4,%lo(sym)($5)
	ulw	$4,0x12345($5)
	usw	$4,0x12345($5)
	ush	$4,2($5)
	ulh	$4,2($5)
	ulhu	$4,0x7FFF($5)
	usw	$4,sym
	ulw	$4,sym+4
	j	$31
	.data
sym:	.word	0
