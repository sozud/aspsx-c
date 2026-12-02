# options: -G8
	.sdata
sd1:	.word	1
sd2:	.half	2
	.lcomm	sb1,4
	.comm	cm1,4
	.comm	cm2,16
	.extern	ex1,4
	.extern	ex2,32
	.data
d1:	.word	3
	.text
	lw	$2,sd1
	lh	$3,sd2
	sw	$2,sd1
	lw	$4,sb1
	lw	$5,cm1
	lw	$6,cm2
	lw	$7,ex1
	lw	$8,ex2
	lw	$9,d1
	la	$10,sd1
	la	$11,cm1
	lw	$2,sd1+4
	sw	$2,sd1($3)
	lw	$2,undef1
	.sdata
sd3:	.word	sd1
