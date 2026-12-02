	.text
	nop
	.if	1
	ori	$4,$0,1
	.else
	ori	$4,$0,2
	.endif
	.if	0
	ori	$4,$0,3
	.else
	ori	$4,$0,4
	.endif
	.IF	0
	.if	1
	ori	$4,$0,5
	.ENDIF
lab:	.else
	ori	$4,$0,6
x: .endif
	.Endif
	.if	2-2
  .if 1
	ori	$4,$0,7
 .endif
	.endif
	ori	$4,$0,8
	.equ	val,0x1234
	ori	$4,$0,val
	.fill	3
	.align	2
	.fill	300
	.fill	0
	.skip	6
	.title	some title here
	.section	.mysec
	ori	$4,$0,9
	.section	.text
	ori	$4,$0,10
	.section	.mysec
	ori	$4,$0,11
	.text
	.end
