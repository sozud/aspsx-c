# options: -G0
	.rdata
msg:
	.ascii	"hi\000"
	.data
	.globl	table
table:
	.word	f
	.word	msg
	.word	ext_data+4
	.text
	.globl	f
	.ent	f
f:
	.frame	$sp,24,$31
	addiu	$sp,$sp,-24
	sw	$31,16($sp)
	la	$4,msg
	jal	ext_func
	lw	$2,counter
	beq	$2,$0,.L1
	sw	$2,shared
.L1:
	lw	$31,16($sp)
	addiu	$sp,$sp,24
	j	$31
	.end	f
	.lcomm	counter,4
	.comm	shared,8
