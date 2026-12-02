	.file	1 "a.c"
	.text
	.globl	f
	.globl	f
f:	nop
	.extern	e1, 4
	.extern	e2
	.comm	c1,8
	.lcomm	l1,3
	.lcomm	l2,5
	.word	e1,e2,c1,l1,l2,u1
	la	$4,u2
	.ctors
	.word	f
	.dtors
	.word	f
