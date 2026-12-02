# options: -G8 -g0
	.lcomm	s1,4
	.lcomm	s2,8
	.lcomm	b1,9
	.sdata
	.word	s1,s2,b1
	.ent	f
f:	nop
	.ln	2
	.end	f
