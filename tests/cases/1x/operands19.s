	.text
lab:	nop
	tne	$1,lab
	tne	$1,$7
	tne	$1,($7)
	tne	$1,4($7)
	tne	$1,$2,$9
	tne	$1
