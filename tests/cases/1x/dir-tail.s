	.text
lab:	nop
	.ent	f
f:	nop
	.type	1 x
	.tag	lab x
	.space	4 x
	.scl	1 x
	.size	1 x
	.dim	1 x
	.val	lab x
	.val	und+lab
	.ln	1 x
	.ln	2
	.line	1 x
	.loc	1 2 x
	.lcomm	q1,4 x
	.lcomm	q2,0x10000
	.lcomm	q3,0
	.comm	q4,4 x
	.byte	1 x
	.byte	0x10000
	.byte	-1,-128
	.half	-5
	.half	1 x
	.word	1 x
	.floble	1.5 x
	.double	1.5 x
	.ascii	"a" x
	.align	2 x
	.even	x
	.byte	1
	.even
	.globaQ	x
	.globl	lab x
	.set	mXcro
	.set	maXro
	.set	rXorder
	.set	reoXder
	.set	reordXr
	.set	vXlatile
	.set	voXatile
	.set	volaXile
	.set	volatXle
	.set	noaX
	.set	atX
	.set	at x
	.def	.bbx
	.def	.ab
	.def	.b
	.def	lab x
	.def	.bf
	.line	3
	.endef
	.frame	$sp,8,$31 x
	.mask	1,2 x
	.end	f
	.ent	g x
	.text	x
	.file	1 "a.c" x
	.include	"nofile" x
