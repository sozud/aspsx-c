# options: -G8 -x
	.extern	x,4
	.text
	lw	$2,x
	la	$3,x
	.equ	x,8
