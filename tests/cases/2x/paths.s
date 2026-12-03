# options: -g -G0
	.file	1 "/abs.c"
	.file	2 "//srv/x.c"
	.file	3 "D:/x.c"
	.file	4 "a//b.c"
	.file	5 "..foo.c"
	.file	6 "C:/../x.c"
	.file	7 "C:/a/b/../x.c"
	.file	8 "./x.c"
	.file	9 "a/../y.c"
	.text
	.ent	f
f:	nop
	.loc	1 1
	nop
	.end	f
