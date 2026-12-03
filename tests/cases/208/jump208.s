# 2.08: j / jal to a constant are encoded in place; a symbol known in pass 2 is patched without a segment check
	.text
	j	0x1234
	jal	0x80010000
	j	later
	jal	far
	j	ext
	jal	0x9000000c
later	=	0x2004
far	=	0x90000000
