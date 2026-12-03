# 2.08: the overflow check of div / rem rd,rs,rt has 1770h for break 6
	.text
	div	$2,$3,$4
	rem	$5,$6,$7
	divu	$2,$3,$4
	remu	$2,$3,$4
	div	$3,$4
	mul	$2,$3,$4
	mulo	$2,$3,$4
