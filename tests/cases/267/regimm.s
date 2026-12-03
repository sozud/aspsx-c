	.text
g:
	addiu	$4,$5,$6
	addi	$4,$5,$6
	ori	$4,$5,$6
	xori	$4,$5,$6
	subiu	$4,$5,10
	subi	$4,$5,$6
	addiu	$4,$5,100
	slti	$4,$5,-5
	sltiu	$4,$5,5
	bgt	$4,10,g
	bgtu	$4,$5,g
	abs	$4,$5
	j	$31
