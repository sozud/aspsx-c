# options: -G8 -mfp64
	.text
lab:	l.d	$f2,0($4)
	s.d	$f4,0x7FFB($4)
	l.d	$f2,0x7FFC($4)
	l.d	$f2,sym($4)
	s.d	$f2,0x100
	l.d	$f2,0x8000
	s.d	$f2,gsym
	l.d	$f2,sym
	li.d	$f4,-2.25
	li.s	$f6,3.5
	.set	nomacro
	l.d	$f2,sym($4)
	.data
sym:	.word	0
	.sdata
gsym:	.word	0
