# options: -g -G0
	.file	1 "a.c"
	.text
	.ent	f
f:	.frame	$sp,8,$31
	.mask	0x80000000,-4
	.fmask	0x00300000,-8
	nop
	.end	f
	.ent	g
g:	.fmask	0,4
	nop
	.end	g
	.ent	h
h:	nop
	.end	h
