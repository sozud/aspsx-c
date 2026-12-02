	.text
	nop
	.byte	1,2
	ori	$4,$0,10
	.byte	9
	addiu	$5,$6,3
	.half	0x7777
	subu	$7,$8,4
	.byte	1,2,3
	andi	$4,$4,0xFF
	subu	$2,$3,0x8000
	subu	$2,$3,-32768
	sub	$2,$3,5
	subu	$2,$3,0x12345
	subu	$2,$3,sym
	subu	$2,0x7FFF
	subiu	$2,$3,-1
	.data
sym:	.word	0
