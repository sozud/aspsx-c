# options: -s grp -0 -G0
	.sdata
sd1:	.word	1
	.data
d1:	.word	2
	.text
	lw	$2,sd1
	lw	$3,d1
	div	$4,$5,$6
	rem	$4,$5,$6
	divu	$4,$5,$6
	.section	.extra
	nop
