+x:	nop
	.text
lab:	nop
	b	lab+0x40000
	b	lab-0x40000
	beq	$1,$2,5
	b	6
	.file	1 "ab\..\c.c"
	.file	2 "..x.c"
	.file	3 ".x.c"
	.file	4 "C:\..\..\a.c"
	.file	5 "ab\cd\..\..\e.c"
