	.text
1:	nop
12:	nop
	b	1b
	b	12b
	b	12f
	b	1f
	b	0b1f
	.word	0b101, 0x1f, 017f, 100f
12:	nop
1:	nop
99:	nop
	b	99b
1a:	nop
123:	nop
