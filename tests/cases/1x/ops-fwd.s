start:	beq	$1,$2,fwd
	nop
back:	bne	$3,$4,back
	b	start
fwd:	bgez	$5,start
	beq	$1,$2,undef
	la	$4,start
	la	$5,undef+8
	lw	$6,fwd
	sw	$7,undef
	sll	$1,$2,fwd-start
	addiu	$1,$2,fwd-back
	ori	$3,$4,undef
x	=	5
	addiu	$1,$2,x
	beq	$1,$2,start+4
