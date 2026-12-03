# options: -G8
# env: SN_PATH=sdk
	.comm	cm1,4
	.globl	unused
	.text
	lw	$2,cm1
	lw	$2,sd1
	.sdata
sd1:	.word	1
