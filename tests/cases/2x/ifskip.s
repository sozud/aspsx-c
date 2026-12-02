	.text
	.if	0
	ori	$4,$0,1
lab1:	.if 1
	ori	$4,$0,2
	.endif
lab2 .else
	ori	$4,$0,3
	.ENDIF
	ori	$4,$0,4
	.if	0
	.endifx
	.elsex
	.iff
	.Else
	ori	$4,$0,5
	.EndIf
	.if	0
  .if 1
  .else
  .endif
 .else
	ori	$4,$0,6
 .endif
	.if	0
x:.endif
	ori	$4,$0,7
	.endif
	.if	1
	ori	$4,$0,8
	.else
	.if	1
	ori	$4,$0,9
	.endif
	.endif
	.if	0
	.IF	1
	.ELSE
	.ENDIF
	.eLsE
	ori	$4,$0,10
	.eNdIf
	.if	0
.endif
	ori	$4,$0,11
	.endif
	.if	0
lab3:
	.endif	junk
	.endif
	ori	$4,$0,12
