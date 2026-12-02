	.text
	.set	noreorder
	b	l1
	b	l1
	nop
	beq	$2,$3,l1
	li	$2,0x12345
	nop
	j	l1
	jal	l1
	nop
	jr	$31
	la	$2,sym
	nop
	bne	$2,$0,l1
	ulw	$2,0($3)
	nop
	beqz	$2,l1
	abs	$2,$3
	nop
	bgez	$2,l1
	seq	$2,$3,$4
	nop
	syscall
	break
	syscall	5
	break	7
	break	1,2
	abs	$2,$3
	abs	$2
	neg	$2,$3
	negu	$2
	not	$2,$3
	not	$2
	rol	$2,$3,4
	rol	$2,4
	ror	$2,$3,$4
	ulw	$2,4($3)
	ulh	$2,4($3)
	ulhu	$2,sym
	ush	$2,4($3)
	usw	$2,sym
	seq	$2,$3,$4
	sne	$2,$3,5
	sge	$2,$3,$4
	sgt	$2,$3,5
	sle	$2,$3,7
	slt	$2,$3
	slt	$2,$3,$4
	.set	nomacro
	abs	$2,$3
	rol	$2,$3,4
	ulw	$2,4($3)
	seq	$2,$3,$4
	li	$2,0x12345
	lw	$2,sym
	mul	$2,$3,$4
	div	$2,$3,$4
	addiu	$2,$3,0x12345
	bge	$2,$3,l1
	nop
	.set	macro
	.set	noat
	abs	$2,$3
	rol	$2,$3,4
	ulw	$2,4($3)
	sgt	$2,$3,5
	lw	$2,sym($3)
	.set	at
	.set	reorder
	lw	$2,0($3)
	abs	$4,$2
	lw	$2,0($3)
	not	$4,$2
	lw	$2,0($3)
	ulw	$4,0($2)
	mult	$2,$3
	mflo	$4
	mult	$4,$5
	mfhi	$2
	beq	$2,$0,l1
	sw	$2,0($4)
l1:	nop
	.data
sym:	.word	0
