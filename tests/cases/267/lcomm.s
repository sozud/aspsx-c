	.file	1 "a/b/c.c"
	.file	2 "foo\bar.h"
	.text
	.loc	1 10
m:	nop
	.loc	2 20
	nop
	.loc	1 30
	j	$31
	.lcomm	buf1,3
	.lcomm	buf2,12
	.lcomm	buf3,40
	.lcomm	buf4,1
	.lcomm	buf5,6
