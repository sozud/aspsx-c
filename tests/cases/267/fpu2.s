# options: -G8
	.text
	l.d	$f0,0x12345($4)
	s.d	$f2,0x7FFC($4)
	l.d	$f4,dsym
	s.d	$f4,gsym
	l.d	$f6,dsym+4($5)
	l.d	$f8,-0x8000($4)
	l.d	$f8,0x7FFF($4)
	l.d	$f8,8
	lwc1	$f0,0($4)
	add.d	$f2,$f0,$f0
	.byte	1
	li.d	$f2,2.5
	li.s	$f2,2.5
	li.d	$4,2.5
	li.d	$f4,-1e300
	j	$31
	.data
dsym:	.double	1.0
	.sdata
gsym:	.word	0,0
