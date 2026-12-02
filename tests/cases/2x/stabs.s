	.text
f:	nop
	.stabs	"___CTOR_LIST__",22,0,0,f
	.stabs	"___DTOR_LIST__",22,0,0,g+4
	nop
	.data
	.word	1
	.stabs	"___CTOR_LIST__",22,0,0,ext
g:	.word	2
