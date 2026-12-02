# options: -g -G0
	.file	1 "a.c"
	.text
c1:	= 5
	.def	c1
	.scl	3
	.endef
	.globl	c2
c2:	= 7
	.def	v1
	.val	later
	.scl	2
	.endef
	.def	v2
	.val	cm
	.dim	2
	.endef
	.def	v3
	.val	ex
	.size	4
	.tag	s
	.endef
	.data
	.word	ex+c3
	.word	cm-c3
later:	.word	1
c3:	= 3
	.comm	cm,4
	.extern	ex,4
