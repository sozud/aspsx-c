# options: -G0
	.rdata
	.word 0x44444444
	.section .rodata # maspsx-keep
	.word 0x11111111 # maspsx-keep
	.align 3
L1:
	.word 0x22222222
	.word L1
	.text
	.align 2
	la $2,L1
