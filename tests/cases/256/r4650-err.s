# options: -G0 -m4650
	.text
lab:	mul	5,$3,$4
	mul	$2,5,$4
	mul	$2,$3,5
	mul	$2,$3
	mad	5,$3
	mad	$2,5
	mad	$2
	madx	$2,$3
	madd	$2,$3
	mad.s	$f0,$f2
