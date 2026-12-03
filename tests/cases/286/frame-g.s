# options: -G8 -c -g
	.file	1 "x.c"
	.text
	.globl	f
	.ent	f
f:	.frame	$sp,32,$31
	.loc	1 2
	addiu	$sp,$sp,-32
	.loc	1 3
	addiu	$sp,$sp,32
	j	$31
	.end	f
