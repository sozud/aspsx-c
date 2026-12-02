	.file	1 "b.c"
	.text
lab:	nop
	.ent	f
f:	nop
	.begin	lab 5
	.begin	3 4
	.begin	und 6
	.def	loc
	.val	lab
	.scl	1
	.endef
	.bend	und 7
	.bend	8 9
	.def	.bb
	.val	und
	.line	10
	.endef
	.def	.eb
	.val	12
	.line	11
	.endef
	.bend	f 12
	.end	f
	.def	g1
	.val	und
	.scl	2
	.endef
	.def	g2
	.val	cm
	.endef
	.def	g3
	.val	f
	.endef
	.comm	cm,4
	.globl	und
