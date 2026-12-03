# options: -G8 -s grp
	.comm	cm1,4
	.text
	lw	$2,cm1
	lw	$2,cm1+4
	lw	$2,sd1
	.sdata
sd1:	.word	1
