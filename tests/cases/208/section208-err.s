# 2.08: .section with a name; keywords are not lowered
	.text
	.section .text
	.section=1
lab:	.section=2
	.sectio
	NOP
	.TEXT
	Nop
	nop
