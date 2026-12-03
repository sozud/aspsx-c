# options: -G8 -s grp
# -s without .section (2.08 has none)
	.sdata
sd1:	.word	1
	.data
d1:	.word	2
	.text
	lw	$2,sd1
	lw	$3,d1
