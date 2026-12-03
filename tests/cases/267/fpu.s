	.text
k:
	l.d	$f0,8($4)
	s.d	$f0,8($4)
	l.s	$f2,4($4)
	li.d	$f2,1.5
	li.s	$f4,2.5
	l.d	$f6,dsym
	j	$31
	.data
dsym:	.double	1.0
