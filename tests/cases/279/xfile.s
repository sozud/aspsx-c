# options: -G8 -xy@names.txt
	.extern	small1,4
	.extern	small2,4
	.extern	big1,4
	.extern	x,4
	.extern	y,4
	.text
	lw	$2,small1
	lw	$2,small2
	lw	$2,big1
	lw	$2,x
	lw	$2,y
