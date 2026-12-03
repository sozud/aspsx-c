# options: -G0 -g -Pinc/dir/
	.file	1 "a/b/c.c"
	.file	2 "foo\\bar.h"
	.file	3 "plain.c"
	.file	4 "dir/"
	.text
	.loc	1 10
m:	nop
	.loc	2 20
	nop
	.loc	3 30
	nop
	.loc	4 40
	j	$31
