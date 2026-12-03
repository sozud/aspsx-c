	.text
	.ent	f
f:	.frame	$sp
	.frame	$sp,16
	.begin	undef*2
	.bend	undef*2
	.end	f
	.doubx	1
	.set	macxx
	.set	reoxx
	.data,
	li	$2,(1+2
	.def	v
	.val	undef+1
	.endef
	mul.s	5,$f2,$f4
	add.s	$f0,5,$f2
	cvt.ds	$f0,$f2
	trunc.wx $f0,$f2,$3
	.set	mips2
	sqrx	$f0,$f2
	.set	mips4
	c.eq.s	$f1,$f2,$f4
	uld	5,0($3)
