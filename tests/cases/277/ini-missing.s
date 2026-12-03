# options: -G8 -x
# env: SN_PATH=nowhere PSYQ_PATH=sdk
	.extern	small1,4
	.extern	small2,4
	.extern	nogp1,4
	.extern	crsym,4
	.extern	lfsym,4
	.extern	nul,4
	.extern	b,4
	.extern	after1,4
	.extern	after2,4
	.extern	x,4
	.extern	a,4
	.text
	lw	$2,small1
	lw	$2,small2
	lw	$2,nogp1
	lw	$2,crsym
	lw	$2,lfsym
	lw	$2,nul
	lw	$2,b
	lw	$2,after1
	lw	$2,after2
	lw	$2,x
	lw	$2,a
