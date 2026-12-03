# options: -g -G0
	.text
	.ent	main
main:	nop
	.begin	fwd 5
	nop
	.bend	fwd 6
	.begin	und 7
	.bend	und 8
	.begin	main 9
	.bend	8 10
fwd:	nop
	.end	main
	.ent	g
	nop
	.end	g
