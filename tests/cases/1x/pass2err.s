	.byte	b300
	.byte	bm1
	.half	h1
	.half	hm1
	.half	hbig
	addiu	$1,$2,sbig
	ori	$1,$2,um1
	sll	$1,$2,sh40
	sll	$1,$2,shm1
	sll	$1,$2,sh3
	lui	$1,ubig
	lui	$1,um1
	j	jfar
b300	=	300
bm1	=	-1
h1	=	0x1234
hm1	=	-2
hbig	=	0x12345
sbig	=	0x9000
um1	=	-1
sh40	=	40
shm1	=	-1
sh3	=	3
ubig	=	0x10000
jfar	=	0x12345678
