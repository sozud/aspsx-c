	.text
lab:	nop
	bc0x	lab
	cop2Q	1
	div	$1,$2,lab
	jalr	$1,$2,$3
