# options: -G0 -c
	.text
	.globl	f
	.ent	f
f:	.frame	$sp,32,$31
	.mask	0x80000000,-8
	addiu	$sp,$sp,-32
	sw	$31,24($sp)
	addiu	$2,$2,1
	sw	$4,-4($sp)
	lw	$31,24($sp)
	addiu	$sp,$sp,32
	j	$31
	.end	f
	.ent	g
g:	.frame	$sp,40,$31
	subu	$sp,$sp,40
	sw	$4,40($sp)
	addu	$sp,$sp,40
	j	$31
	.end	g
	.ent	h
h:	.frame	$sp,24,$31
	addiu	$sp,$sp,-24
	lw	$2,sym($sp)
	addiu	$sp,$sp,24
	.end	h
	.ent	i
i:	.frame	$fp,24,$31
	addiu	$sp,$sp,-24
	addiu	$sp,$sp,24
	.end	i
	.ent	j1
j1:	.frame	$sp,8,$31
	addiu	$sp,$sp,-8
	addiu	$sp,$sp,8
	.end	j1
	.ent	k
k:	.frame	$sp,0x7FC0,$31
	addiu	$sp,$sp,-0x7FC0
	addiu	$sp,$sp,0x7FC0
	.end	k
	.ent	l
l:	.frame	$sp,0x7FBC,$31
	addiu	$sp,$sp,-0x7FBC
	addiu	$sp,$sp,0x7FBC
	.end	l
	.ent	m
m:	.frame	$sp,16,$31
	addiu	$sp,$sp,-16
	addiu	$sp,$sp,-16
	addiu	$sp,$sp,16
	.end	m
	.ent	n
n:	.frame	$sp,16,$31
	addiu	$sp,$sp,16
	addiu	$sp,$sp,16
	addiu	$sp,$sp,-16
	.end	n
	.ent	o
o:	.frame	$sp,16,$31
	addiu	$sp,$sp,-16
	.end	o
	.ent	p
p:	.frame	$sp,16,$31
	addiu	$sp,$sp,16
	.end	p
	.ent	q
q:	.frame	$sp,32,$31
	.frame	$fp,32,$31
	addiu	$sp,$sp,-32
	la	$sp,32($sp)
	.end	q
	.ent	r
r:	.frame	$sp,32,$31
	addiu	$sp,$sp,-32
	lw	$2,16($sp)
	lw	$2,($sp)
	lw	$2,32($sp)
	addiu	$sp,$sp,32
	.end	r
	.ent	s
s:	.frame	$sp,32,$31
	.frame	$sp,8,$31
	addiu	$sp,$sp,-32
	addiu	$sp,$sp,32
	.end	s
	.ent	t
t:	.frame	$sp,32,$31
	addiu	$sp,$sp,-32
	addiu	$sp,$sp,32
	.end	t
	addiu	$sp,$sp,-8
	.ent	u
u:	.frame	$sp,32,$31
	addiu	$sp,$sp,-32
	addiu	$sp,$sp,0
	addiu	$sp,$sp,32
	.end	u
	.ent	v
v:	.frame	$sp,32,$31
	.set	noreorder
	addiu	$sp,$sp,-32
	j	$31
	addiu	$sp,$sp,32
	.set	reorder
	.end	v
