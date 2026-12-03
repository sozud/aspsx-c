	.text
	lui	$2,%ho(sym)
	lui	$2,%hi sym
	lui	$2,%hi(sym
	lui	$2,%
	addiu	$2,$2,%lo(sym)+4
	nop
	.data
sym:	.word	1
