	.text
	.globl	f
f:
	lui	$2,%hi(sym)
	addiu	$2,$2,%lo(sym)
	lw	$3,%lo(sym)($2)
	sw	$3,%lo(sym+8)($2)
	lui	$4,%hi(sym+0x12345)
	la	$5,sym
	lwc1	$f0,%lo(sym)($2)
	j	$31
	.data
sym:	.word	0,1,2,3
