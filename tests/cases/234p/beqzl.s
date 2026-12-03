	.text
	.set	noreorder
	beqzl	$2,l1
	nop
	beqzl	$3,und
l1:	nop
	.set	reorder
	beqzl	$4,l1
