# options: -G0 -g
	.text
	.file	1 "x.c"
	.loc	1 1
	.ent	f
f:	.frame	$sp,16,$31
	.byte	1
lab:	nop
	.byte	1
	.even
	.global	gx
	.globl	ga,gb
	.short	0xFFFF
	.ln	5
	.include 'i' 
	.def	v
	.val	5
	.type	4
	.endef
	l.d	$f2,-0x8001
	.end	f
gx:
ga:
gb:
