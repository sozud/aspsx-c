# options: -g -G0
	.file	1 "a.c"
	.file	2 "inc/b.h"
	.loc	1 3
	nop
	.file	1 "a.c"
	.text
	.globl	f
	.ent	f
f:
	.loc	1 10
	nop
	.loc	1 11
	nop
	nop
	.loc	1 300
	nop
	.loc	1 70000
	nop
	nop
	.loc	1 12
	j	$31
	.end	f
	.globl	g
	.ent	g
g:
	.loc	1 20
	nop
	.end	g
