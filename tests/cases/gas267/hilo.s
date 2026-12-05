	.lcomm	big,69632
	.lcomm	v,4
	.lcomm	w,4
	.text
gcc2_compiled.:
 #APP
	.word	0x11111111
	.set	push
	.set	pop
 #NO_APP
	.globl	f
f:
	j	$31
	.globl	h
h:
	.set	noreorder
	lui	$2,%hi(v)
	sw	$0,0($sp)
	addiu	$2,$2,%lo(v)
	addiu	$4,$4,%lo(w)
	.set	reorder
 #APP
	.word	0x22222222
	.set	push
	.set	pop
 #NO_APP
	.set	noreorder
	lui	$4,%hi(w)
	lui	$7,%hi(f)
	addiu	$7,$7,%lo(f)
	j	$31
	nop
	.set	reorder
