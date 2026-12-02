	.text
	sgt	$2,$3,sym
	sgtu	$4,$5,sym+4
	.set	nomacro
	sgt	$2,$3,sym
	.data
sym:	.word	0
