# options: -G8
# 2.08: no $gp addressing: .comm stays in .bss, .extern is ignored
	.extern	ext1,4
	.comm	cm1,4
	.comm	cm2,16
	.lcomm	lc1,4
	.lcomm	lc2,16
	.sdata
sd1:	.word	1
	.text
	lw	$2,ext1
	lw	$2,cm1
	sw	$2,cm2
	lw	$2,lc1
	lb	$2,sd1
	lw	$2,cm1+4
	la	$2,cm1
	lwc2	$1,lc1
