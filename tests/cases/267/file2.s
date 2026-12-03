# options: -G0 -g
	.file	1 "a/b/c.c"
	.file	7 "x\\y\\z.h"
	.file	1 "d.c"
	.text
	.loc	1 10
	.ent	m
m:	nop
	.loc	7 20
	nop
	.loc	1 21
	nop
	.end	m
	j	$31
