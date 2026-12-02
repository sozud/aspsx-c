# options: -g -G0
	.file	1 "test.c"
	.file	2 "inc.h"
	.text
	.align	2
	.globl	main
	.loc	1 10
	.ent	main
main:
	.frame	$sp,24,$31
	.mask	0x80000000,-8
	.loc	1 11
	addiu	$sp,$sp,-24
	.loc	1 12
	nop
	.loc	1 300
	nop
	.loc	1 70000
	nop
	.loc	2 5
	nop
	.loc	1 70000
	nop
	.loc	1 70001
	nop
	.def	main
	.val	main
	.scl	2
	.type	0x24
	.endef
	.def	arr
	.val	8
	.scl	3
	.type	0x30
	.size	40
	.dim	10,2
	.tag	foo
	.endef
	.def	.bb
	.val	main
	.line	3
	.endef
	.def	.eb
	.val	main+8
	.line	4
	.endef
	.def	.bf
	.val	main
	.line	2
	.endef
	.def	.ef
	.val	.
	.line	9
	.endef
	.def	cst
	.val	cst2
	.scl	3
	.endef
cst2	=	77
	.end	main
	.ent	f2
f2:	nop
	.ln	3
	.end	f2
