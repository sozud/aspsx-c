# options: -g -G0
	.file	1 "src/a.c"
	.text
	.globl	f
	.loc	1 3
	.ent	f
f:
	.frame	$sp,24,$31
	addiu	$sp,$sp,-24
	.loc	1 4
	sw	$31,16($sp)
	.loc	1 5
	lw	$31,16($sp)
	addiu	$sp,$sp,24
	j	$31
	.end	f
	.file	2 "src/b.h"
	.loc	2 7
	.ent	g
g:
	.frame	$sp,0,$31
	j	$31
	.end	g
