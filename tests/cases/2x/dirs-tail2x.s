	.text
	.ent	f
f:	nop
	.frame	$sp,0,$31 x
	.frame	4,0,$31
	.frame	$sp,0,4
	.mask	0,0 x
	.mask	0
	.fmask	0,0 x
	.fmask	0
	.begin	1 2 x
	.bend	1 2 x
	.def	d
	.dim	1 x
	.scl	1 x
	.size	4 x
	.tag	t x
	.type	1 x
	.val	1 x
	.line	1 x
	.endef
	.def	e x
	.end	f x
	.end	f
	.ent	g x
	.align	2 x
	.byte	1 x
	.short	1 x
	.lcomm	lc,4 x
	.comm	cm,4 x
	.comm	cm2
	.globl	gx y
	.ln	1 x
	.skip	4 x
	.org	0 x
	.doublx	1
	.doubl	1
	.exterx	e,4
	.exten	e,4
	.evex
	.evenx
	.datx
	.filx
	.fix
	.dx
	.ex
	.fx
	.glx
	.globx
	.setx
	.set	x
	.set	mipx
	.set	mips9
	.set	reordex
	.set	noreordex
	.set	volatilx
	.set	nomx
	.set	mx
	.set	nox
	.set	novolatilx
	.include	"nothere.h" x
	.asciiz	"abc
	.asciiz	"a\x"
