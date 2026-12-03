# options: -G8
	.sdata
gsym:	.word	0
	.lcomm	bsym,4
	.comm	csym,4
	.text
lab:	lwc1	$f2,gsym
	swc1	$f2,gsym
	lwc1	$f2,bsym+4
	swc2	$2,gsym
	l.d	$f2,gsym
	s.d	$f2,bsym
	l.d	$f2,csym
	l.d	$f2,undef
	l.d	$f2,gsym+4
	l.d	$f2,lab+undef
	l.d	$f2,undef+lab
	l.d	$f2,lab+lab
	lwc1	$f2,undef+lab
	lwc1	$f2,lab+lab
	swc1	$f2,0x100
	swc2	$2,0x100
	lwc1	$f2,0x100
	lw	$2,0($3)
	sw	$2,gsym
	.set	mips2
	beq	$2,$3,lab
	bne	$2,$3,lab
	bgtz	$2,lab
	blez	$2,lab
	.set	mips3
	ceil.w.s $f0,$f2
	floor.w.s $f0,$f2
	round.w.s $f0,$f2
	cvt.w.s	$f0,$f2
	.set	mips4
	truncu.w.s $f0,$f2,$3
	move	$2,$3
	c.f.s	$f2,$f4
	c.un.s	$f2,$f4
	c.ueq.s	$f2,$f4
	c.ult.s	$f2,$f4
	c.ole.s	$f2,$f4
	c.ule.s	$f2,$f4
	c.sf.s	$f2,$f4
	c.seq.s	$f2,$f4
	c.nge.s	$f2,$f4
	c.ngt.s	$f2,$f4
	c.olt.s	$f2,$f4
	c.le.s	$f2,$f4
