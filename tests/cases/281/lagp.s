# options: -G8
	.comm	cm1,4
	.comm	cm2,64
	.lcomm	lc1,4
	.lcomm	lc2,16
	.globl	gd
	.sdata
sd1:	.word	1
gd:	.word	2
	.section	.sbss
sb1:	.space	4
	.data
dd1:	.word	0
	.text
f:	la	$4,sd1
	la	$4,gd
	la	$4,sd1+4
	la	$4,sb1
	la	$4,cm1
	la	$4,cm1+2
	la	$4,lc1
	la	$4,lc2
	la	$4,cm2
	la	$4,dd1
	la	$4,dd1+4
	la	$4,4($5)
	la	$4,f
	la	$4,und
	la	$4,und+4
	la	$4,sd1($5)
	la	$4,0x12345678
	lw	$28,0($4)
	la	$5,sd1
	.set	noreorder
	lw	$28,0($4)
	la	$5,sd1
	b	f
	la	$5,sd1
	.set	reorder
	j	$31
