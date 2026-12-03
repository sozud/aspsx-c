# 2.08: branch displacements are patch 1Ah (any 16-bit value), not 1Eh
	.set	noreorder
	.text
	beq	$2,$3,ext
	bc1t	ext2
	b	fwd
	nop
	.space	0x1fffc
fwd:	bne	$2,$0,fwd2
	nop
fwd2:	nop
