# options: -G8
	.comm	cm1,4
	.comm	cm2,64
	.lcomm	lc1,4
	.globl	gd
	.text
f:	lw	$2,cm1
	lw	$2,cm1+4
	lw	$2,4+cm1
	lw	$2,cm1-4
	lw	$2,cm1+4+4
	sw	$3,cm1+2
	lw	$2,cm2+4
	lw	$2,lc1
	lw	$2,lc1+4
	lw	$2,sd1
	lw	$2,sd1+4
	lw	$2,gd
	lw	$2,fwd
	lw	$2,fwd+8
	lw	$2,undef+4
	lwc2	$2,cm1+8
	swc2	$2,sd1
	lw	$2,cm1($4)
	lw	$2,cm1+4($4)
	la	$4,cm1+4
	lw	$4,0($28)
	lw	$5,cm1
	j	$31
	.sdata
sd1:	.word	1
gd:	.word	2
fwd:	.word	3
