# options: -G8
# 2.72D: $gp accesses are patch 64h (as 2.77), sym+n is not $gp-relative and
# ul* / us* keep the 2.67 order; no dli
	.comm	cm1,4
	.lcomm	lc1,8
	.text
	lw	$2,cm1
	sw	$2,lc1
	lw	$2,cm1+4
	lw	$2,lc1+4
	lwc2	$1,cm1
	ulw	$2,lc1
	usw	$2,lc1
	ulw	$2,4($3)
