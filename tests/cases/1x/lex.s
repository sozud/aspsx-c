	.word	1+\
    2
	.word	3\4
	.ascii	"a\"b\\c\n\t\r\b\f\101\7"
	.ascii	"open
	.word	'a,'\n,'\\
	.word	'
	.word	'\
	.word	0b101,0B11,0x1F,0XaB,0xff,017,0,09
	nop ; nop;nop
  	  nop   # comment
	.word	  1  ,  2
	


	€
lab:   .word   lab
	.ascii	"xy"
# a comment
	nop
	.word	5 # trailing
	nop	\