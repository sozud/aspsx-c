	.text
a:	lui	$2,%hi(sym+4)
	addiu	$2,$2,%lo(sym+4)
	lw	$3,%lo(sym)($2)
	addu	$4,$3,$3
	lh	$5,%lo(sym)($3)
	sw	$5,%lo(sym)($5)
	lw	$3,%hi(sym)($2)
	lwc1	$f2,%lo(sym)($2)
	swc1	$f2,%lo(sym)($2)
	lw	$6,%lo(sym)
	ori	$7,$7,%lo(sym)
	li	$8,%lo(sym)
	lui	$9,%hi(123456)
	addiu	$9,$9,%lo(123456)
	lui	$10, %hi (sym)
	la	$11,%lo(sym)
	j	$31
	.data
sym:	.word	1,2,3
