	.text
f:
	lw	$10,0($6)
 #APP
	mtc2	$10, $8
 #NO_APP
	lw	$11,0($6)
 #APP
	addu	$2, $11, $zero
 #NO_APP
	j	$31
