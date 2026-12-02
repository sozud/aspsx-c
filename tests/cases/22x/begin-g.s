# options: -g -G0
	.file	1 "b.c"
	.text
	.ent	f
f:	nop
	.begin	3 4
	.begin	und 6
	.bend	und 7
	.def	.bb
	.val	und
	.line	10
	.endef
	.def	.eb
	.val	12
	.line	11
	.endef
	.bend	8 9
	.end	f
