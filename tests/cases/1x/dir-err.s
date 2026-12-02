	.alig	2
	.aligned 2
	.asci	"x"
	.ascii	x
	.ascii	"a","b\x"
	.ascii	"q"z
	.align	44,7
	.align	2,3
	.align	6
	.byte	300
	.byte	-200
	.half	0x12345
	.half	-40000
	.byte	und
	.half	und
	.word	und2
	.set	foo
	.set	noat x
	.set	nofoo
	.set	reord
	.set	volatil
	.globl	a,b c
	.comm	cc 4
	.comm	cc,und
	.lcomm	lc2;8
	.lcomm	lc3+8
	.begin	main,5
	.begin	3
	.bend	und
	.begin	main+main
	.bend	4,5
	.frame	$sp,8
	.frame	3,4,5
	.mask	1
	.ent	f
	.frame	$sp,8,$31,
	.mask	1,2,3
	.end	f
	.endx
	.end f g
	.endef
	.endefx
	.file	3 noquote.c
	.file	4 "../a/./b\\c.c"
	.file	5 "D:x\\..\\y.c"
	.file	6 "\\\\srv\\s.c"
	.dim	1,2,3,4,5,6,7,8,9,10
	.val	a+b
	.zz
	.q
	.
	.1
	.text	x
	.data
	.rdata
	.sdata
	.even
	.even
	.space	3
	.space	und
	.double	1.5,2
	.floble	1e
	.floble	1,2
	.short	5
	.hword	6
	.long	7
	.extern	x
	.fmask	1
1:	nop
	b	1b
	b	1f
1:	nop
2:	nop
	b	2b
x:	.include "inc/a.s"
	.include inc/a.s
	.include 'inc/b.s'
	.include "nofile.s"
	nop
