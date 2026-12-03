# octal escapes: 2.21 on take at most three digits (ORed), 1.x / 2.08 any
	.data
	.ascii "\1234\18\19x\0777\7"
	.byte '\18
	.byte '\9+1
	.file 1 "a\1234\18.s"
