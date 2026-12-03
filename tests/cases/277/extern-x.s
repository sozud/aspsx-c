# options: -G8 -x
	.extern	small1,4
	.extern	small2,8
	.extern	big1,9
	.extern	zero,0
	.extern	neg,-1
	.text
f:	lw	$2,small1
	lw	$3,small2+4
	sw	$3,small2
	lw	$4,big1
	lw	$5,zero
	lw	$5,neg
	la	$6,small1
	lw	$7,small1($4)
	j	$31
