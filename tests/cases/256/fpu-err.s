	.text
lab:	add.x	$f0,$f2
	add.l	$f0,$f2
	add.w	$f0,$f2
	add.	$f0,$f2
	add.s
	add.s$f0,$f2
	add.s	$f0,$f2,5
	add.s	5,$f2
	add.s	$f0,5
	add.s	$f0,$2
	add.s	$f0,$f2,$f4,$f6
	add.s	$f0,$f2,$f4,$6
	add.s	$f0,$f2,$f4,$6,$7
	abs.s	5
	abs.s	$f0,5
	abs.s	$f0,$f2,$f4
	abs.w	$f0
	cvt.l.s	$f0,$f2
	cvt.x.s	$f0,$f2
	cvt	$f0,$f2
	cvt.d.d	$f0,$f2
	cvt.s.s	$f0,$f2
	cvt.w.w	$f0,$f2
	cvt.d.l	$f0,$f2
	c.xx.s	$f0,$f2
	c.eq.w	$f0,$f2
	c.eq.s	$f0
	c.eq.s	$f0,$f2,$4
	c.eq.s	5,$f2
	c.eq.s	$f0,6
	c.e.s	$f0,$f2
	c.n.s	$f0,$f2
	c.nx.s	$f0,$f2
	c.o.s	$f0,$f2
	c.olx.s	$f0,$f2
	c.s.s	$f0,$f2
	c.sex.s	$f0,$f2
	c.u.s	$f0,$f2
	c.uex.s	$f0,$f2
	c.ulx.s	$f0,$f2
	c.l.s	$f0,$f2
	c.ngx.s	$f0,$f2
	mfc1	$2,$3
	mfc1	$f2,$f3
	mfc2	$2,$f3
	mfc1	5,$f2
	mfc1	$2,7
	mfc1	$2
	mfc4	$2,$3
	cfc1	$2,$f31
	ctc1	5,$31
	ctc1	$2,5
	lwc1	$2,0($3)
	lwc1	$f2,$f3
	lwc1	$f2,($f3)
	lwc1	$f2,4($f3)
	lwc1	$f2,$3
	lwc1	5,0($2)
	lwc1	$f2,4($3
	lwc4	$f2,4($3)
	cop2	0x2000000
	cop2
	cop2	1 2
	cop5	1
