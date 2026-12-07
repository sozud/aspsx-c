	.text
	.globl	f
f:
	j	$31
 #APP
	.globl	f_alias
	.set	f_alias, f
 #NO_APP
