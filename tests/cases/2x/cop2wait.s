	.text
	.set	noreorder
	mtc2	$2,$5
	cop2	0x10
	ctc2	$2,$30
	nop
	cop2	0x11
	lwc2	$3,0($4)
	nop
	nop
	cop2	0x12
	mfc2	$2,$5
	cop2	0x13
	swc2	$3,0($4)
	cop2	0x14
	mtc0	$2,$12
	cop2	0x15
	mtc2	$2,$5
	cop0	0x10
	mtc2	$2,$5
	cop2	val
	mtc2	$2,$5
	b	l1
	cop2	0x16
l1:	nop
	.set	reorder
	mtc2	$2,$5
	cop2	0x17
val:	=	0x1234
