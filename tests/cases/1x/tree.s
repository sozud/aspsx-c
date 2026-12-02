	.text
start:
	.word	f1+f2
	.word	ext1+3
	.word	3+ext1
	.word	f1-f2
	.word	ext1-3
	.word	3-ext1
	.word	f1*f2
	.word	ext1*3
	.word	3*ext1
	.word	f1/f2
	.word	ext1/3
	.word	3/ext1
	.word	f1%f2
	.word	ext1%3
	.word	3%ext1
	.word	f1&f2
	.word	ext1&3
	.word	3&ext1
	.word	f1|f2
	.word	ext1|3
	.word	3|ext1
	.word	f1^f2
	.word	ext1^3
	.word	3^ext1
	.word	f1<<f2
	.word	ext1<<3
	.word	3<<ext1
	.word	f1>>f2
	.word	ext1>>3
	.word	3>>ext1
	.word	f1/z0
	.word	f1%z0
	.word	-fwdl
	.word	~fwdl
	.word	fwdl-start
	.word	fwdl+start
	.word	fwdl-ext1
	.word	ext1-fwdl
	.word	fwdl-dlab
	.word	dlab-fwdl
	.word	(fwdl-start)*f1
	.word	f1*(fwdl-start)
	.word	cm
	.word	cm+4
	beq	$1,$2,odd
	beq	$1,$2,fwdl
	.byte	1
odd:	.byte	2,3,4
fwdl:	nop
	.comm	cm,4
	.data
dlab:	.word	0
f1	=	100
f2	=	7
z0	=	0
