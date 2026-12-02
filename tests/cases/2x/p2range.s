# options: -g -G0
	.file	1 "a.c"
	.text
	.loc	1 3
	.byte	fw1
	.half	fw2
	addiu	$2,$3,fw3
	addiu	$2,$3,fw6
	lw	$2,fw3($0)
	ori	$2,$3,fw4
	addi	$2,$3,fw7
	.byte	fw8
	.half	fw9
	.loc	1 4
	sll	$2,$3,fw5
fw1:	= 300
fw2:	= 70000
fw3:	= 40000
fw6:	= -40000
fw4:	= 70000
fw5:	= 40
fw7:	= 40000
fw8:	= -200
fw9:	= -40000
