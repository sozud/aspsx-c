# options: -G8
	.text
	la	$4,x+y
	la	$4,(x+y)+4
	la	$4,x+sd1
	la	$4,sd1+sd1
	la	$4,4+sd1
	la	$4,sd1-4
	la	$4,cm1+4+4
	la	$4,fwd
	la	$4,fwd+8
	.comm	cm1,4
	.sdata
sd1:	.word	1
fwd:	.word	3
