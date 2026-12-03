	.file	1 "x.c"
	.loc	1 2
	.ln	3
	.text
	.globl	f
	.ent	f
f:	.loc	1 3
	addu	$2,$4,$5
	.ln	2
	.loc	1 4
	j	$31
	.end	f
	.ln	5
	.ent	g
g:	.frame	$sp,8,$31
	.mask	0x80000000,-4
	.loc	1 7
	nop
	.end	g
	.ln	1
