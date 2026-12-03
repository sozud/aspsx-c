# options: -g -G0
	.file	1 "test.c"
	.text
	.align	2
	.globl	main
	.loc	1 10
	.ent	main
main:
	.frame	$sp,24,$31
	.mask	0x80000000,-8
	addiu	$sp,$sp,-24
	nop
	.def	.bb
	.val	main
	.line	3
	.endef
	.def	.eb
	.val	main+8
	.line	4
	.endef
	.def	.zz
	.val	main
	.scl	3
	.endef
	.def	.abc
	.val	main
	.scl	3
	.endef
	.end	main
	.globl	_f2
	.ent	_f2
_f2:	.def	.bf
	.val	_f2
	.line	2
	.endef
	nop
	.def	.ef
	.val	.
	.line	9
	.endef
