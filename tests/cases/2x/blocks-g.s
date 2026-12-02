# options: -g -G0
	.file	1 "b.c"
	.text
lab:	nop
	.ent	f
f:	nop
	.begin	lab 5
	.def	loc
	.val	lab
	.scl	1
	.endef
	.def	loc2
	.val	und
	.scl	1
	.endef
	.def	loc3
	.val	cm
	.scl	1
	.endef
	.def	loc4
	.val	ex
	.scl	1
	.endef
	.def	loc5
	.val	f+4
	.scl	1
	.endef
	.def	arr
	.val	4
	.scl	1
	.dim	3,4
	.size	48
	.tag	str
	.endef
	.def	arr2
	.val	lab
	.scl	1
	.dim	3
	.endef
	.def	arr3
	.val	und
	.scl	1
	.tag	t
	.endef
	.def	arr4
	.val	f
	.size	8
	.endef
	.begin	f+4 6
	.bend	f+4 7
	.begin	f 8
	.bend	und 9
	.bend	f 12
	.end	f
	.ent	g
g:	nop
	.begin	g 1
	.begin	g 2
	.bend	g 3
	.begin	g 4
	.bend	cm 5
	.bend	ex 6
	.end	g
	.comm	cm,4
	.extern	ex,4
	.globl	und
