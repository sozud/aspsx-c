	.text
	tlbp
	tlbr
	tlbwi
	tlbwr
	tlbp	junk
	.byte	1
	tlbr
	.byte	1
	tlbwi x
	.byte	1
	tlbwr
	.byte	1
	tlbp
	lw	$2,0($3)
	tlbr
	addu	$4,$2,$2
	tlbr	x
	tlbwr	x
