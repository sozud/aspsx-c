	.file	1 "test.c"
	.set	noreorder
	.text
	.align	2
	.globl	main
	.ent	main
main:
	.frame	$sp,24,$31
	.mask	0x80000000,-8
	.fmask	0x00000000,0
	addiu	$sp,$sp,-24
	sw	$31,16($sp)
	la	$4,str
	jal	printf
	nop
1:	b	1b
	nop
	.end	main
	.rdata
	.align	2
str:	.ascii	"hello\n\000"
	.asciz	"z"
	.byte	1,2,-3,255
	.half	0x1234,-1
	.word	main,str+4,7
	.data
	.word	ext
	.byte	ext2
	.half	ext3
	.align	5
	.floble	1.5
	.double	2.25
	.even
	.space	10
	.sdata
	.comm	cm,8
	.lcomm	lc,4
	.lcomm	lb,100
	.globl	lc
	.extern	foo
	.set	reorder
	.set	at
	.set	noat
	.set	macro
	.set	volatile
	.set	novolatile
