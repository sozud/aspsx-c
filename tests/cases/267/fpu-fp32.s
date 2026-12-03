# options: -G0 -mfp32
	.text
	l.d	$f0,8($4)
	s.d	$f0,dsym
	li.d	$f2,1.5
	j	$31
	.data
dsym:	.double	1.0
