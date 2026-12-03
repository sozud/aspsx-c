	.text
	.set	noreorder
l1:	b	l1
	addi	$2,$3,0x12345
	b	l1
	lwc2	$1,sym($3)
	b	l1
	lwc2	$1,0x12345($3)
	b	l1
	lwc2	$1,sym
	nop
	lwc2	$1,und+4
	beq	$2,0,l1
	nop
	b	l1
	beq	$2,5,l1
	nop
	bgt	$2,0,l1
	nop
	bgt	$2,$0,l1
	nop
	b	l1
	bgt	$2,$3,l1
	nop
	jalr	$3,$3
	jalr	$31
	jal	$31
	jal	$4,$4
	.word	1<3,64>2,1<<3,64>>2
	.byte	1
	li.s	$2,1.5
	li.d	$2,2.5
	addu	$f2,$3,$4
	addu	$2,$f3,$4
	lw	$2,($f2)
	lw	$2,4($f2)
	mfc2	$2,$f3
	.set	vo
	.set	volat
	.set	volatilx
	.asciz	"ab","cd"
	.asciz	abc
	.endeg
	lwc2	$1,und+und2
	lwc2	$1,(sym+4)
	lwc2	$1,und*2
	.set	volx
	.data
sym:	.word	0
