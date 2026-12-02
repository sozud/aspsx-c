# options: -G8
	.text
	sw	$2,bridges+24
	lw	$3,bridges
	.ent	f
f:
	.frame	$sp,0,$31		# vars= 0
	.end	f
