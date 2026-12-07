# options: -g -G0
	.file	1 "a.c"
	.text
	.globl	f
	.ent	f
f:
	.frame	$sp,0,$31
	.loc	1 2
	j	$31
	.end	f
	.file	2 "b.h"
	.globl	g
	.ent	g
g:
	.frame	$sp,0,$31
	.loc	2 3
	j	$31
	.end	g
