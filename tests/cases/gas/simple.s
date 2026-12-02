# options: -G0
	.text
f:
	.include "include/labels.inc"
	lw $2,0($4)
	addu $3,$2,$2
	jr $31
	nop
	.data
	.align 1
d:
	.half 1
