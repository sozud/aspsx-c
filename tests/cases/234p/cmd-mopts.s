# args: -mips1 -mips2 -mips3 -mips4 -mcpu=r3000 -mcpu=R4000 -mcpu=5000 -mcpu=r7000 -mcpu=9000 -mfp32 -mfp64 -m4650 in.s -oout.obj
	.text
	mflo	$2
	mult	$3,$4
