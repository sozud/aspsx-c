	.text
	.globl	start
start:
l0:	addiu	$4,$5,0
	nop
	.word	l0,ext2
l3:	addiu	$4,$5,3
	beq	$1,$2,l0
	beq	$1,$2,l0
	lw	$3,6($sp)
	.word	l4,ext0
l8:	addiu	$4,$5,8
l9:	addiu	$4,$5,9
	nop
	beq	$1,$2,l6
	.word	l9,ext5
l13:	addiu	$4,$5,13
	beq	$1,$2,l9
	.word	l12,ext1
l16:	addiu	$4,$5,16
	nop
	nop
l19:	addiu	$4,$5,19
l20:	addiu	$4,$5,20
	la	$4,ext21+21
	nop
	beq	$1,$2,l18
l24:	addiu	$4,$5,24
	beq	$1,$2,l20
l26:	addiu	$4,$5,26
l27:	addiu	$4,$5,27
	beq	$1,$2,l23
	beq	$1,$2,l24
l30:	addiu	$4,$5,30
l31:	addiu	$4,$5,31
l32:	addiu	$4,$5,32
	beq	$1,$2,l28
l34:	addiu	$4,$5,34
l35:	addiu	$4,$5,35
	nop
	la	$4,ext37+37
	lw	$3,38($sp)
l39:	addiu	$4,$5,39
	nop
	nop
l42:	addiu	$4,$5,42
	beq	$1,$2,l38
	.word	l41,ext2
	.word	l42,ext3
	nop
	beq	$1,$2,l42
	nop
	lw	$3,49($sp)
	beq	$1,$2,l45
	la	$4,ext1+51
	nop
	nop
	la	$4,ext4+54
	la	$4,ext5+55
l56:	addiu	$4,$5,56
l57:	addiu	$4,$5,57
	.word	l55,ext2
	beq	$1,$2,l54
l60:	addiu	$4,$5,60
	la	$4,ext11+61
	.word	l59,ext6
	lw	$3,63($sp)
	beq	$1,$2,l59
	beq	$1,$2,l60
	la	$4,ext16+66
	.word	l64,ext4
	la	$4,ext18+68
	beq	$1,$2,l64
	beq	$1,$2,l65
l71:	addiu	$4,$5,71
l72:	addiu	$4,$5,72
	.word	l70,ext3
	nop
	la	$4,ext25+75
	beq	$1,$2,l71
l77:	addiu	$4,$5,77
	la	$4,ext28+78
	nop
	.word	l77,ext3
	la	$4,ext31+81
	nop
l83:	addiu	$4,$5,83
	la	$4,ext34+84
	nop
	la	$4,ext36+86
	beq	$1,$2,l82
l88:	addiu	$4,$5,88
	la	$4,ext39+89
	nop
l91:	addiu	$4,$5,91
	.word	l89,ext1
	nop
	nop
	.word	l92,ext4
	nop
	la	$4,ext47+97
	la	$4,ext48+98
	beq	$1,$2,l94
l100:	addiu	$4,$5,100
	nop
	la	$4,ext2+102
l103:	addiu	$4,$5,103
	la	$4,ext4+104
	beq	$1,$2,l100
	beq	$1,$2,l101
	beq	$1,$2,l102
	la	$4,ext8+108
	lw	$3,9($sp)
	lw	$3,10($sp)
	beq	$1,$2,l106
l112:	addiu	$4,$5,112
l113:	addiu	$4,$5,113
l114:	addiu	$4,$5,114
	la	$4,ext15+115
	nop
	.word	l114,ext5
	.word	l115,ext6
	nop
l120:	addiu	$4,$5,120
	nop
	lw	$3,22($sp)
l123:	addiu	$4,$5,123
l124:	addiu	$4,$5,124
l125:	addiu	$4,$5,125
	.word	l123,ext0
l127:	addiu	$4,$5,127
l128:	addiu	$4,$5,128
	lw	$3,29($sp)
	beq	$1,$2,l125
l131:	addiu	$4,$5,131
l132:	addiu	$4,$5,132
	la	$4,ext33+133
l134:	addiu	$4,$5,134
l135:	addiu	$4,$5,135
	.word	l133,ext3
	beq	$1,$2,l132
	beq	$1,$2,l133
	beq	$1,$2,l134
l140:	addiu	$4,$5,140
	beq	$1,$2,l136
	beq	$1,$2,l137
l143:	addiu	$4,$5,143
l144:	addiu	$4,$5,144
	nop
	la	$4,ext46+146
l147:	addiu	$4,$5,147
	lw	$3,48($sp)
	nop
l150:	addiu	$4,$5,150
l151:	addiu	$4,$5,151
l152:	addiu	$4,$5,152
	.word	l150,ext6
l154:	addiu	$4,$5,154
	.word	l152,ext1
	lw	$3,56($sp)
	la	$4,ext7+157
l158:	addiu	$4,$5,158
	nop
	.word	l157,ext6
	la	$4,ext11+161
l162:	addiu	$4,$5,162
	lw	$3,63($sp)
	beq	$1,$2,l159
	la	$4,ext15+165
	beq	$1,$2,l161
	lw	$3,67($sp)
l168:	addiu	$4,$5,168
l169:	addiu	$4,$5,169
	nop
	nop
	beq	$1,$2,l167
	nop
	beq	$1,$2,l169
	nop
	.word	l173,ext1
	beq	$1,$2,l172
l178:	addiu	$4,$5,178
l179:	addiu	$4,$5,179
	nop
l181:	addiu	$4,$5,181
	nop
	nop
	la	$4,ext34+184
l185:	addiu	$4,$5,185
	nop
	nop
	.word	l185,ext6
	la	$4,ext39+189
	beq	$1,$2,l185
	beq	$1,$2,l186
l192:	addiu	$4,$5,192
	lw	$3,93($sp)
	beq	$1,$2,l189
l195:	addiu	$4,$5,195
l196:	addiu	$4,$5,196
	lw	$3,97($sp)
l198:	addiu	$4,$5,198
	beq	$1,$2,l194
	beq	$1,$2,l195
	nop
	nop
l203:	addiu	$4,$5,203
l204:	addiu	$4,$5,204
	beq	$1,$2,l200
	nop
	.word	l204,ext4
	beq	$1,$2,l203
l209:	addiu	$4,$5,209
	lw	$3,10($sp)
	nop
	nop
	beq	$1,$2,l208
	nop
	lw	$3,15($sp)
	beq	$1,$2,l211
	nop
l218:	addiu	$4,$5,218
	.word	l216,ext2
l220:	addiu	$4,$5,220
l221:	addiu	$4,$5,221
	nop
l223:	addiu	$4,$5,223
	.word	l221,ext0
	lw	$3,25($sp)
	nop
	beq	$1,$2,l222
	beq	$1,$2,l223
l229:	addiu	$4,$5,229
	nop
	lw	$3,31($sp)
	nop
	nop
l234:	addiu	$4,$5,234
	la	$4,ext35+235
l236:	addiu	$4,$5,236
l237:	addiu	$4,$5,237
l238:	addiu	$4,$5,238
	nop
	.word	l237,ext2
	nop
	beq	$1,$2,l237
	lw	$3,43($sp)
	.word	l241,ext6
	beq	$1,$2,l240
	la	$4,ext46+246
l247:	addiu	$4,$5,247
l248:	addiu	$4,$5,248
l249:	addiu	$4,$5,249
	nop
	la	$4,ext1+251
	nop
	beq	$1,$2,l248
l254:	addiu	$4,$5,254
	.word	l252,ext3
	nop
l257:	addiu	$4,$5,257
	lw	$3,58($sp)
l259:	addiu	$4,$5,259
l260:	addiu	$4,$5,260
	nop
l262:	addiu	$4,$5,262
l263:	addiu	$4,$5,263
	nop
	beq	$1,$2,l260
l266:	addiu	$4,$5,266
l267:	addiu	$4,$5,267
l268:	addiu	$4,$5,268
	.word	l266,ext3
l270:	addiu	$4,$5,270
	nop
	beq	$1,$2,l267
	nop
	nop
l275:	addiu	$4,$5,275
l276:	addiu	$4,$5,276
	beq	$1,$2,l272
l278:	addiu	$4,$5,278
	lw	$3,79($sp)
l280:	addiu	$4,$5,280
l281:	addiu	$4,$5,281
	nop
l283:	addiu	$4,$5,283
	la	$4,ext34+284
	beq	$1,$2,l280
	beq	$1,$2,l281
l287:	addiu	$4,$5,287
	nop
	nop
	nop
l291:	addiu	$4,$5,291
l292:	addiu	$4,$5,292
	lw	$3,93($sp)
	nop
	la	$4,ext45+295
	lw	$3,96($sp)
	lw	$3,97($sp)
l298:	addiu	$4,$5,298
	la	$4,ext49+299
	beq	$1,$2,l295
l301:	addiu	$4,$5,301
l302:	addiu	$4,$5,302
l303:	addiu	$4,$5,303
	nop
	beq	$1,$2,l300
	lw	$3,6($sp)
	lw	$3,7($sp)
	nop
	beq	$1,$2,l304
	beq	$1,$2,l305
	beq	$1,$2,l306
	beq	$1,$2,l307
	nop
	nop
	beq	$1,$2,l310
	beq	$1,$2,l311
	la	$4,ext17+317
	la	$4,ext18+318
	la	$4,ext19+319
l320:	addiu	$4,$5,320
l321:	addiu	$4,$5,321
l322:	addiu	$4,$5,322
l323:	addiu	$4,$5,323
	la	$4,ext24+324
l325:	addiu	$4,$5,325
l326:	addiu	$4,$5,326
	lw	$3,27($sp)
l328:	addiu	$4,$5,328
	.word	l326,ext0
	beq	$1,$2,l325
	nop
l332:	addiu	$4,$5,332
	la	$4,ext33+333
	.word	l331,ext5
l335:	addiu	$4,$5,335
	nop
l337:	addiu	$4,$5,337
	.word	l335,ext2
	nop
	nop
	beq	$1,$2,l336
l342:	addiu	$4,$5,342
	la	$4,ext43+343
	nop
l345:	addiu	$4,$5,345
	nop
l347:	addiu	$4,$5,347
	nop
l349:	addiu	$4,$5,349
	beq	$1,$2,l345
	nop
	nop
	nop
	nop
	.word	l352,ext5
	lw	$3,56($sp)
l357:	addiu	$4,$5,357
	beq	$1,$2,l353
l359:	addiu	$4,$5,359
	.word	l357,ext3
	lw	$3,61($sp)
l362:	addiu	$4,$5,362
l363:	addiu	$4,$5,363
	nop
	nop
	la	$4,ext16+366
	la	$4,ext17+367
	nop
	beq	$1,$2,l364
	beq	$1,$2,l365
	beq	$1,$2,l366
l372:	addiu	$4,$5,372
l373:	addiu	$4,$5,373
	lw	$3,74($sp)
	beq	$1,$2,l370
	la	$4,ext26+376
l377:	addiu	$4,$5,377
	beq	$1,$2,l373
l379:	addiu	$4,$5,379
l380:	addiu	$4,$5,380
l381:	addiu	$4,$5,381
	nop
	beq	$1,$2,l378
	beq	$1,$2,l379
	lw	$3,85($sp)
l386:	addiu	$4,$5,386
l387:	addiu	$4,$5,387
	la	$4,ext38+388
	la	$4,ext39+389
	lw	$3,90($sp)
	beq	$1,$2,l386
	lw	$3,92($sp)
	.word	l390,ext1
l394:	addiu	$4,$5,394
	beq	$1,$2,l390
	beq	$1,$2,l391
l397:	addiu	$4,$5,397
	beq	$1,$2,l393
	la	$4,ext49+399
	nop
	nop
l402:	addiu	$4,$5,402
	lw	$3,3($sp)
l404:	addiu	$4,$5,404
l405:	addiu	$4,$5,405
	la	$4,ext6+406
	nop
l408:	addiu	$4,$5,408
	.word	l406,ext3
	nop
	beq	$1,$2,l406
	lw	$3,12($sp)
	nop
	beq	$1,$2,l409
	.word	l412,ext2
	.word	l413,ext3
	la	$4,ext17+417
	nop
	nop
	nop
	la	$4,ext21+421
l422:	addiu	$4,$5,422
l423:	addiu	$4,$5,423
l424:	addiu	$4,$5,424
	la	$4,ext25+425
	.word	l423,ext6
l427:	addiu	$4,$5,427
	lw	$3,28($sp)
	.word	l426,ext2
	beq	$1,$2,l425
	la	$4,ext31+431
l432:	addiu	$4,$5,432
	.word	l430,ext6
l434:	addiu	$4,$5,434
	nop
	nop
	lw	$3,37($sp)
l438:	addiu	$4,$5,438
	nop
	nop
l441:	addiu	$4,$5,441
	.word	l439,ext1
	nop
	lw	$3,44($sp)
	.word	l442,ext4
	beq	$1,$2,l441
	nop
	nop
	beq	$1,$2,l444
	nop
	beq	$1,$2,l446
l452:	addiu	$4,$5,452
	beq	$1,$2,l448
l454:	addiu	$4,$5,454
	nop
	nop
l457:	addiu	$4,$5,457
	lw	$3,58($sp)
	beq	$1,$2,l454
l460:	addiu	$4,$5,460
l461:	addiu	$4,$5,461
l462:	addiu	$4,$5,462
	.word	l460,ext1
l464:	addiu	$4,$5,464
l465:	addiu	$4,$5,465
	beq	$1,$2,l461
l467:	addiu	$4,$5,467
	lw	$3,68($sp)
	lw	$3,69($sp)
	nop
l471:	addiu	$4,$5,471
l472:	addiu	$4,$5,472
	la	$4,ext23+473
l474:	addiu	$4,$5,474
	la	$4,ext25+475
l476:	addiu	$4,$5,476
	lw	$3,77($sp)
	.word	l475,ext2
	nop
	nop
	la	$4,ext31+481
	beq	$1,$2,l477
	nop
	.word	l481,ext1
	la	$4,ext35+485
	beq	$1,$2,l481
l487:	addiu	$4,$5,487
l488:	addiu	$4,$5,488
	nop
l490:	addiu	$4,$5,490
	.word	l488,ext1
	la	$4,ext42+492
	nop
	.word	l491,ext4
	nop
l496:	addiu	$4,$5,496
	la	$4,ext47+497
	la	$4,ext48+498
	beq	$1,$2,l494
	la	$4,ext0+500
	beq	$1,$2,l496
	la	$4,ext2+502
l503:	addiu	$4,$5,503
	beq	$1,$2,l499
	beq	$1,$2,l500
	beq	$1,$2,l501
	beq	$1,$2,l502
	.word	l505,ext4
	lw	$3,9($sp)
	beq	$1,$2,l505
	lw	$3,11($sp)
	beq	$1,$2,l507
l513:	addiu	$4,$5,513
l514:	addiu	$4,$5,514
l515:	addiu	$4,$5,515
	la	$4,ext16+516
	nop
	nop
	la	$4,ext19+519
	nop
	beq	$1,$2,l516
	nop
	beq	$1,$2,l518
	.word	l521,ext6
	nop
	beq	$1,$2,l521
l527:	addiu	$4,$5,527
	lw	$3,28($sp)
	la	$4,ext29+529
	beq	$1,$2,l525
l531:	addiu	$4,$5,531
	beq	$1,$2,l527
	beq	$1,$2,l528
	beq	$1,$2,l529
	nop
	la	$4,ext36+536
	.word	l534,ext5
	nop
	.word	l536,ext0
	beq	$1,$2,l535
	.word	l538,ext2
	lw	$3,42($sp)
	lw	$3,43($sp)
	lw	$3,44($sp)
	beq	$1,$2,l540
	lw	$3,46($sp)
	lw	$3,47($sp)
	nop
	.word	l546,ext3
	nop
	.word	l548,ext5
	nop
	lw	$3,53($sp)
	beq	$1,$2,l549
l555:	addiu	$4,$5,555
	.word	l553,ext3
	nop
	la	$4,ext8+558
l559:	addiu	$4,$5,559
	nop
	beq	$1,$2,l556
	beq	$1,$2,l557
l563:	addiu	$4,$5,563
	la	$4,ext14+564
	.word	l562,ext5
	beq	$1,$2,l561
	beq	$1,$2,l562
	lw	$3,68($sp)
l569:	addiu	$4,$5,569
	la	$4,ext20+570
	nop
	lw	$3,72($sp)
	beq	$1,$2,l568
	lw	$3,74($sp)
	lw	$3,75($sp)
l576:	addiu	$4,$5,576
l577:	addiu	$4,$5,577
	nop
l579:	addiu	$4,$5,579
l580:	addiu	$4,$5,580
	nop
	la	$4,ext32+582
	beq	$1,$2,l578
	la	$4,ext34+584
	.word	l582,ext4
l586:	addiu	$4,$5,586
	lw	$3,87($sp)
	.word	l585,ext0
	nop
l590:	addiu	$4,$5,590
	lw	$3,91($sp)
l592:	addiu	$4,$5,592
	la	$4,ext43+593
l594:	addiu	$4,$5,594
	.word	l592,ext0
	nop
	beq	$1,$2,l592
l598:	addiu	$4,$5,598
	nop
	.word	l597,ext5
	nop
l602:	addiu	$4,$5,602
	nop
	lw	$3,4($sp)
	beq	$1,$2,l600
	beq	$1,$2,l601
	.word	l604,ext5
	.word	l605,ext6
l609:	addiu	$4,$5,609
	lw	$3,10($sp)
l611:	addiu	$4,$5,611
	nop
	beq	$1,$2,l608
	nop
	.word	l612,ext6
	lw	$3,16($sp)
l617:	addiu	$4,$5,617
	la	$4,ext18+618
l619:	addiu	$4,$5,619
l620:	addiu	$4,$5,620
	.word	l618,ext5
	beq	$1,$2,l617
	.word	l620,ext0
l624:	addiu	$4,$5,624
	.word	l622,ext2
	.word	l623,ext3
	beq	$1,$2,l622
l628:	addiu	$4,$5,628
	beq	$1,$2,l624
	beq	$1,$2,l625
l631:	addiu	$4,$5,631
l632:	addiu	$4,$5,632
l633:	addiu	$4,$5,633
	la	$4,ext34+634
	nop
l636:	addiu	$4,$5,636
l637:	addiu	$4,$5,637
	.word	l635,ext1
	nop
	nop
	lw	$3,41($sp)
	beq	$1,$2,l637
	nop
l644:	addiu	$4,$5,644
	lw	$3,45($sp)
l646:	addiu	$4,$5,646
	beq	$1,$2,l642
	beq	$1,$2,l643
	beq	$1,$2,l644
l650:	addiu	$4,$5,650
l651:	addiu	$4,$5,651
	nop
	beq	$1,$2,l648
	la	$4,ext4+654
l655:	addiu	$4,$5,655
	.word	l653,ext5
	beq	$1,$2,l652
	la	$4,ext8+658
	nop
	nop
l661:	addiu	$4,$5,661
	.word	l659,ext4
	nop
	beq	$1,$2,l659
	beq	$1,$2,l660
	la	$4,ext16+666
	nop
	beq	$1,$2,l663
	nop
	.word	l667,ext5
l671:	addiu	$4,$5,671
	nop
l673:	addiu	$4,$5,673
l674:	addiu	$4,$5,674
	lw	$3,75($sp)
l676:	addiu	$4,$5,676
	beq	$1,$2,l672
l678:	addiu	$4,$5,678
	beq	$1,$2,l674
	nop
	nop
l682:	addiu	$4,$5,682
l683:	addiu	$4,$5,683
	nop
l685:	addiu	$4,$5,685
l686:	addiu	$4,$5,686
l687:	addiu	$4,$5,687
l688:	addiu	$4,$5,688
l689:	addiu	$4,$5,689
	lw	$3,90($sp)
	.word	l688,ext5
	lw	$3,92($sp)
	nop
	lw	$3,94($sp)
	beq	$1,$2,l690
	lw	$3,96($sp)
	nop
	lw	$3,98($sp)
l699:	addiu	$4,$5,699
l700:	addiu	$4,$5,700
	nop
	la	$4,ext2+702
	beq	$1,$2,l698
	lw	$3,4($sp)
	la	$4,ext5+705
	la	$4,ext6+706
l707:	addiu	$4,$5,707
	beq	$1,$2,l703
	beq	$1,$2,l704
l710:	addiu	$4,$5,710
	nop
	beq	$1,$2,l707
	lw	$3,13($sp)
	.word	l711,ext0
	.word	l712,ext1
	.word	l713,ext2
	.word	l714,ext3
l718:	addiu	$4,$5,718
	nop
l720:	addiu	$4,$5,720
	nop
	nop
	nop
l724:	addiu	$4,$5,724
l725:	addiu	$4,$5,725
	nop
	beq	$1,$2,l722
	beq	$1,$2,l723
	nop
l730:	addiu	$4,$5,730
	la	$4,ext31+731
	beq	$1,$2,l727
l733:	addiu	$4,$5,733
	beq	$1,$2,l729
	.word	l732,ext0
	nop
l737:	addiu	$4,$5,737
	la	$4,ext38+738
l739:	addiu	$4,$5,739
	nop
l741:	addiu	$4,$5,741
l742:	addiu	$4,$5,742
	beq	$1,$2,l738
	.word	l741,ext2
	beq	$1,$2,l740
l746:	addiu	$4,$5,746
	.word	l744,ext5
	nop
	nop
	beq	$1,$2,l745
	beq	$1,$2,l746
l752:	addiu	$4,$5,752
	la	$4,ext3+753
	beq	$1,$2,l749
	beq	$1,$2,l750
	.word	l753,ext0
	nop
	la	$4,ext8+758
l759:	addiu	$4,$5,759
	lw	$3,60($sp)
	beq	$1,$2,l756
	nop
	.word	l760,ext0
	nop
	.word	l762,ext2
	la	$4,ext16+766
	nop
	nop
l769:	addiu	$4,$5,769
l770:	addiu	$4,$5,770
	beq	$1,$2,l766
	la	$4,ext22+772
l773:	addiu	$4,$5,773
	beq	$1,$2,l769
	la	$4,ext25+775
l776:	addiu	$4,$5,776
	nop
	lw	$3,78($sp)
	beq	$1,$2,l774
l780:	addiu	$4,$5,780
	beq	$1,$2,l776
	beq	$1,$2,l777
	.word	l780,ext6
	la	$4,ext34+784
	la	$4,ext35+785
l786:	addiu	$4,$5,786
	nop
	beq	$1,$2,l783
	beq	$1,$2,l784
l790:	addiu	$4,$5,790
	nop
	beq	$1,$2,l787
	nop
	nop
	nop
	nop
	nop
	nop
	nop
l800:	addiu	$4,$5,800
	la	$4,ext1+801
	la	$4,ext2+802
	nop
	.word	l801,ext6
	.word	l802,ext0
	.word	l803,ext1
	beq	$1,$2,l802
	nop
	lw	$3,9($sp)
	beq	$1,$2,l805
	beq	$1,$2,l806
	nop
	la	$4,ext13+813
l814:	addiu	$4,$5,814
l815:	addiu	$4,$5,815
	lw	$3,16($sp)
	la	$4,ext17+817
	nop
l819:	addiu	$4,$5,819
	beq	$1,$2,l815
	.word	l818,ext2
l822:	addiu	$4,$5,822
l823:	addiu	$4,$5,823
	la	$4,ext24+824
l825:	addiu	$4,$5,825
l826:	addiu	$4,$5,826
l827:	addiu	$4,$5,827
	lw	$3,28($sp)
	la	$4,ext29+829
l830:	addiu	$4,$5,830
l831:	addiu	$4,$5,831
	nop
	lw	$3,33($sp)
l834:	addiu	$4,$5,834
	nop
l836:	addiu	$4,$5,836
	beq	$1,$2,l832
	nop
	.word	l836,ext6
l840:	addiu	$4,$5,840
	nop
	la	$4,ext42+842
	nop
	nop
	beq	$1,$2,l840
	lw	$3,46($sp)
	la	$4,ext47+847
	nop
	.word	l846,ext2
	.word	l847,ext3
	nop
	nop
l853:	addiu	$4,$5,853
l854:	addiu	$4,$5,854
	.word	l852,ext1
	.word	l853,ext2
	la	$4,ext7+857
	beq	$1,$2,l853
	beq	$1,$2,l854
	nop
	.word	l858,ext0
	la	$4,ext12+862
l863:	addiu	$4,$5,863
	nop
	beq	$1,$2,l860
l866:	addiu	$4,$5,866
l867:	addiu	$4,$5,867
	lw	$3,68($sp)
l869:	addiu	$4,$5,869
l870:	addiu	$4,$5,870
	beq	$1,$2,l866
	nop
	.word	l870,ext5
	nop
	la	$4,ext25+875
	la	$4,ext26+876
	la	$4,ext27+877
	la	$4,ext28+878
	la	$4,ext29+879
	nop
	nop
	beq	$1,$2,l877
	lw	$3,83($sp)
	beq	$1,$2,l879
	beq	$1,$2,l880
	la	$4,ext36+886
	la	$4,ext37+887
	la	$4,ext38+888
	nop
l890:	addiu	$4,$5,890
	lw	$3,91($sp)
	nop
	.word	l890,ext4
	la	$4,ext44+894
	beq	$1,$2,l890
	beq	$1,$2,l891
	nop
	nop
	lw	$3,99($sp)
	nop
	nop
	nop
	beq	$1,$2,l898
	beq	$1,$2,l899
	.word	l902,ext2
	beq	$1,$2,l901
	.word	l904,ext4
	beq	$1,$2,l903
	beq	$1,$2,l904
	beq	$1,$2,l905
l911:	addiu	$4,$5,911
	beq	$1,$2,l907
	beq	$1,$2,l908
l914:	addiu	$4,$5,914
l915:	addiu	$4,$5,915
l916:	addiu	$4,$5,916
	nop
	la	$4,ext18+918
l919:	addiu	$4,$5,919
	nop
l921:	addiu	$4,$5,921
	la	$4,ext22+922
	.word	l920,ext6
	lw	$3,24($sp)
	beq	$1,$2,l920
	.word	l923,ext2
	beq	$1,$2,l922
	.word	l925,ext4
	beq	$1,$2,l924
	nop
	.word	l928,ext0
l932:	addiu	$4,$5,932
l933:	addiu	$4,$5,933
	nop
l935:	addiu	$4,$5,935
l936:	addiu	$4,$5,936
l937:	addiu	$4,$5,937
	beq	$1,$2,l933
	nop
	beq	$1,$2,l935
	.word	l938,ext3
	nop
l943:	addiu	$4,$5,943
	lw	$3,44($sp)
	nop
	la	$4,ext46+946
	la	$4,ext47+947
	beq	$1,$2,l943
	nop
	nop
l951:	addiu	$4,$5,951
	la	$4,ext2+952
	beq	$1,$2,l948
	lw	$3,54($sp)
l955:	addiu	$4,$5,955
l956:	addiu	$4,$5,956
l957:	addiu	$4,$5,957
	beq	$1,$2,l953
	.word	l956,ext0
	nop
	.word	l958,ext2
	lw	$3,62($sp)
l963:	addiu	$4,$5,963
	beq	$1,$2,l959
	lw	$3,65($sp)
l966:	addiu	$4,$5,966
	la	$4,ext17+967
	nop
l969:	addiu	$4,$5,969
	nop
l971:	addiu	$4,$5,971
	beq	$1,$2,l967
	nop
l974:	addiu	$4,$5,974
	la	$4,ext25+975
	beq	$1,$2,l971
	nop
	nop
l979:	addiu	$4,$5,979
	beq	$1,$2,l975
	nop
	la	$4,ext32+982
l983:	addiu	$4,$5,983
	.word	l981,ext4
	beq	$1,$2,l980
	beq	$1,$2,l981
l987:	addiu	$4,$5,987
	nop
	lw	$3,89($sp)
	nop
	nop
l992:	addiu	$4,$5,992
	la	$4,ext43+993
	beq	$1,$2,l989
	.word	l992,ext1
	nop
l997:	addiu	$4,$5,997
l998:	addiu	$4,$5,998
	.word	l996,ext5
	beq	$1,$2,l995
l1001:	addiu	$4,$5,1001
l1002:	addiu	$4,$5,1002
	la	$4,ext3+1003
	la	$4,ext4+1004
	nop
	la	$4,ext6+1006
	lw	$3,7($sp)
l1008:	addiu	$4,$5,1008
	beq	$1,$2,l1004
l1010:	addiu	$4,$5,1010
	lw	$3,11($sp)
l1012:	addiu	$4,$5,1012
l1013:	addiu	$4,$5,1013
	beq	$1,$2,l1009
	beq	$1,$2,l1010
	beq	$1,$2,l1011
	lw	$3,17($sp)
l1018:	addiu	$4,$5,1018
	nop
	lw	$3,20($sp)
	la	$4,ext21+1021
l1022:	addiu	$4,$5,1022
	beq	$1,$2,l1018
	lw	$3,24($sp)
	lw	$3,25($sp)
	nop
	nop
	beq	$1,$2,l1023
	beq	$1,$2,l1024
	beq	$1,$2,l1025
l1031:	addiu	$4,$5,1031
l1032:	addiu	$4,$5,1032
l1033:	addiu	$4,$5,1033
l1034:	addiu	$4,$5,1034
	la	$4,ext35+1035
	.word	l1033,ext0
	la	$4,ext37+1037
	lw	$3,38($sp)
l1039:	addiu	$4,$5,1039
l1040:	addiu	$4,$5,1040
	la	$4,ext41+1041
	nop
	beq	$1,$2,l1038
l1044:	addiu	$4,$5,1044
l1045:	addiu	$4,$5,1045
	beq	$1,$2,l1041
	lw	$3,47($sp)
l1048:	addiu	$4,$5,1048
l1049:	addiu	$4,$5,1049
	lw	$3,50($sp)
	nop
	beq	$1,$2,l1047
	lw	$3,53($sp)
	la	$4,ext4+1054
l1055:	addiu	$4,$5,1055
	beq	$1,$2,l1051
l1057:	addiu	$4,$5,1057
l1058:	addiu	$4,$5,1058
	.word	l1056,ext2
	lw	$3,60($sp)
l1061:	addiu	$4,$5,1061
l1062:	addiu	$4,$5,1062
	.word	l1060,ext6
l1064:	addiu	$4,$5,1064
	beq	$1,$2,l1060
l1066:	addiu	$4,$5,1066
l1067:	addiu	$4,$5,1067
l1068:	addiu	$4,$5,1068
l1069:	addiu	$4,$5,1069
	beq	$1,$2,l1065
	nop
	lw	$3,72($sp)
l1073:	addiu	$4,$5,1073
	lw	$3,74($sp)
l1075:	addiu	$4,$5,1075
	la	$4,ext26+1076
	beq	$1,$2,l1072
	nop
	beq	$1,$2,l1074
	nop
	lw	$3,81($sp)
	nop
	lw	$3,83($sp)
	nop
	beq	$1,$2,l1080
	lw	$3,86($sp)
	lw	$3,87($sp)
	la	$4,ext38+1088
	la	$4,ext39+1089
	la	$4,ext40+1090
	beq	$1,$2,l1086
	nop
	lw	$3,93($sp)
	la	$4,ext44+1094
l1095:	addiu	$4,$5,1095
	la	$4,ext46+1096
l1097:	addiu	$4,$5,1097
l1098:	addiu	$4,$5,1098
	beq	$1,$2,l1094
	la	$4,ext0+1100
l1101:	addiu	$4,$5,1101
l1102:	addiu	$4,$5,1102
	la	$4,ext3+1103
	beq	$1,$2,l1099
	beq	$1,$2,l1100
l1106:	addiu	$4,$5,1106
	beq	$1,$2,l1102
	lw	$3,8($sp)
	la	$4,ext9+1109
	la	$4,ext10+1110
	nop
	.word	l1109,ext6
	lw	$3,13($sp)
l1114:	addiu	$4,$5,1114
	beq	$1,$2,l1110
	lw	$3,16($sp)
l1117:	addiu	$4,$5,1117
	nop
l1119:	addiu	$4,$5,1119
	nop
l1121:	addiu	$4,$5,1121
	nop
	nop
	beq	$1,$2,l1119
	nop
l1126:	addiu	$4,$5,1126
	nop
	beq	$1,$2,l1123
	beq	$1,$2,l1124
l1130:	addiu	$4,$5,1130
	lw	$3,31($sp)
l1132:	addiu	$4,$5,1132
	lw	$3,33($sp)
	.word	l1131,ext0
	lw	$3,35($sp)
l1136:	addiu	$4,$5,1136
	nop
	nop
	lw	$3,39($sp)
	beq	$1,$2,l1135
	la	$4,ext41+1141
	nop
	beq	$1,$2,l1138
	.word	l1141,ext3
	la	$4,ext45+1145
	beq	$1,$2,l1141
	nop
	beq	$1,$2,l1143
	lw	$3,49($sp)
l1150:	addiu	$4,$5,1150
	beq	$1,$2,l1146
l1152:	addiu	$4,$5,1152
	.word	l1150,ext5
l1154:	addiu	$4,$5,1154
l1155:	addiu	$4,$5,1155
l1156:	addiu	$4,$5,1156
l1157:	addiu	$4,$5,1157
	la	$4,ext8+1158
	beq	$1,$2,l1154
l1160:	addiu	$4,$5,1160
	nop
	nop
	lw	$3,63($sp)
	nop
	nop
l1166:	addiu	$4,$5,1166
	nop
l1168:	addiu	$4,$5,1168
	la	$4,ext19+1169
	beq	$1,$2,l1165
l1171:	addiu	$4,$5,1171
	.word	l1169,ext3
	nop
	beq	$1,$2,l1169
	nop
	beq	$1,$2,l1171
	lw	$3,77($sp)
	nop
	.word	l1176,ext3
l1180:	addiu	$4,$5,1180
	beq	$1,$2,l1176
	beq	$1,$2,l1177
l1183:	addiu	$4,$5,1183
	nop
	beq	$1,$2,l1180
	lw	$3,86($sp)
	lw	$3,87($sp)
	la	$4,ext38+1188
l1189:	addiu	$4,$5,1189
	lw	$3,90($sp)
	nop
l1192:	addiu	$4,$5,1192
	lw	$3,93($sp)
	beq	$1,$2,l1189
	beq	$1,$2,l1190
	.word	l1193,ext6
	nop
l1198:	addiu	$4,$5,1198
	nop
	beq	$1,$2,l1195
	nop
l1202:	addiu	$4,$5,1202
	.word	l1200,ext6
l1204:	addiu	$4,$5,1204
	beq	$1,$2,l1200
	nop
	lw	$3,7($sp)
	.word	l1205,ext4
	beq	$1,$2,l1204
	beq	$1,$2,l1205
	beq	$1,$2,l1206
	.word	l1209,ext1
	.word	l1210,ext2
l1214:	addiu	$4,$5,1214
	beq	$1,$2,l1210
	la	$4,ext16+1216
	la	$4,ext17+1217
	nop
	nop
l1220:	addiu	$4,$5,1220
	beq	$1,$2,l1216
l1222:	addiu	$4,$5,1222
l1223:	addiu	$4,$5,1223
l1224:	addiu	$4,$5,1224
l1225:	addiu	$4,$5,1225
	.word	l1223,ext1
	lw	$3,27($sp)
	.word	l1225,ext3
l1229:	addiu	$4,$5,1229
l1230:	addiu	$4,$5,1230
	nop
	nop
	nop
l1234:	addiu	$4,$5,1234
	beq	$1,$2,l1230
	lw	$3,36($sp)
	.word	l1234,ext5
	nop
	la	$4,ext39+1239
	beq	$1,$2,l1235
l1241:	addiu	$4,$5,1241
	nop
	nop
	nop
	lw	$3,45($sp)
	beq	$1,$2,l1241
l1247:	addiu	$4,$5,1247
	.word	l1245,ext2
	nop
	nop
l1251:	addiu	$4,$5,1251
	la	$4,ext2+1252
	la	$4,ext3+1253
	beq	$1,$2,l1249
	.word	l1252,ext2
	nop
	.word	l1254,ext4
	.word	l1255,ext5
	lw	$3,59($sp)
	lw	$3,60($sp)
	la	$4,ext11+1261
l1262:	addiu	$4,$5,1262
	.word	l1260,ext3
l1264:	addiu	$4,$5,1264
	lw	$3,65($sp)
	beq	$1,$2,l1261
	la	$4,ext17+1267
	lw	$3,68($sp)
	beq	$1,$2,l1264
	nop
l1271:	addiu	$4,$5,1271
l1272:	addiu	$4,$5,1272
	nop
	beq	$1,$2,l1269
l1275:	addiu	$4,$5,1275
	beq	$1,$2,l1271
	la	$4,ext27+1277
	nop
	.word	l1276,ext5
	beq	$1,$2,l1275
	la	$4,ext31+1281
	beq	$1,$2,l1277
	la	$4,ext33+1283
	beq	$1,$2,l1279
l1285:	addiu	$4,$5,1285
	beq	$1,$2,l1281
	beq	$1,$2,l1282
l1288:	addiu	$4,$5,1288
	nop
	beq	$1,$2,l1285
l1291:	addiu	$4,$5,1291
	la	$4,ext42+1292
	nop
	.word	l1291,ext6
	lw	$3,95($sp)
	.word	l1293,ext1
	beq	$1,$2,l1292
l1298:	addiu	$4,$5,1298
l1299:	addiu	$4,$5,1299
	beq	$1,$2,l1295
l1301:	addiu	$4,$5,1301
	beq	$1,$2,l1297
l1303:	addiu	$4,$5,1303
l1304:	addiu	$4,$5,1304
l1305:	addiu	$4,$5,1305
l1306:	addiu	$4,$5,1306
	nop
	la	$4,ext8+1308
l1309:	addiu	$4,$5,1309
	beq	$1,$2,l1305
	nop
	la	$4,ext12+1312
	la	$4,ext13+1313
	beq	$1,$2,l1309
l1315:	addiu	$4,$5,1315
	lw	$3,16($sp)
l1317:	addiu	$4,$5,1317
	.word	l1315,ext2
l1319:	addiu	$4,$5,1319
	.word	l1317,ext4
	beq	$1,$2,l1316
	lw	$3,22($sp)
	la	$4,ext23+1323
l1324:	addiu	$4,$5,1324
	la	$4,ext25+1325
l1326:	addiu	$4,$5,1326
l1327:	addiu	$4,$5,1327
	beq	$1,$2,l1323
l1329:	addiu	$4,$5,1329
	lw	$3,30($sp)
	nop
	beq	$1,$2,l1327
	nop
l1334:	addiu	$4,$5,1334
	.word	l1332,ext5
	beq	$1,$2,l1331
	la	$4,ext37+1337
l1338:	addiu	$4,$5,1338
	nop
l1340:	addiu	$4,$5,1340
	beq	$1,$2,l1336
l1342:	addiu	$4,$5,1342
	nop
	la	$4,ext44+1344
	lw	$3,45($sp)
	.word	l1343,ext2
l1347:	addiu	$4,$5,1347
l1348:	addiu	$4,$5,1348
	nop
	beq	$1,$2,l1345
	nop
	nop
	lw	$3,53($sp)
l1354:	addiu	$4,$5,1354
	nop
	lw	$3,56($sp)
l1357:	addiu	$4,$5,1357
l1358:	addiu	$4,$5,1358
	la	$4,ext9+1359
l1360:	addiu	$4,$5,1360
	nop
	.word	l1359,ext4
	nop
	beq	$1,$2,l1359
	nop
l1366:	addiu	$4,$5,1366
	.word	l1364,ext2
l1368:	addiu	$4,$5,1368
l1369:	addiu	$4,$5,1369
l1370:	addiu	$4,$5,1370
l1371:	addiu	$4,$5,1371
	.word	l1369,ext0
	beq	$1,$2,l1368
	beq	$1,$2,l1369
	lw	$3,75($sp)
l1376:	addiu	$4,$5,1376
	lw	$3,77($sp)
	lw	$3,78($sp)
	nop
	la	$4,ext30+1380
	nop
	nop
	.word	l1380,ext4
	beq	$1,$2,l1379
l1385:	addiu	$4,$5,1385
l1386:	addiu	$4,$5,1386
	nop
l1388:	addiu	$4,$5,1388
	la	$4,ext39+1389
	beq	$1,$2,l1385
l1391:	addiu	$4,$5,1391
l1392:	addiu	$4,$5,1392
	nop
	la	$4,ext44+1394
	nop
	nop
l1397:	addiu	$4,$5,1397
	lw	$3,98($sp)
l1399:	addiu	$4,$5,1399
	beq	$1,$2,l1395
	beq	$1,$2,l1396
	nop
	la	$4,ext3+1403
l1404:	addiu	$4,$5,1404
	la	$4,ext5+1405
	la	$4,ext6+1406
l1407:	addiu	$4,$5,1407
	beq	$1,$2,l1403
	nop
	nop
	.word	l1408,ext4
l1412:	addiu	$4,$5,1412
	nop
	beq	$1,$2,l1409
	nop
l1416:	addiu	$4,$5,1416
l1417:	addiu	$4,$5,1417
	nop
l1419:	addiu	$4,$5,1419
l1420:	addiu	$4,$5,1420
	la	$4,ext21+1421
	nop
	nop
	beq	$1,$2,l1419
	nop
	.word	l1423,ext5
	nop
	lw	$3,28($sp)
	beq	$1,$2,l1424
	nop
	beq	$1,$2,l1426
	nop
	la	$4,ext33+1433
	nop
	beq	$1,$2,l1430
	beq	$1,$2,l1431
	la	$4,ext37+1437
	beq	$1,$2,l1433
l1439:	addiu	$4,$5,1439
	la	$4,ext40+1440
	nop
l1442:	addiu	$4,$5,1442
	nop
	.word	l1441,ext2
	.word	l1442,ext3
	beq	$1,$2,l1441
	nop
	.word	l1445,ext6
	la	$4,ext49+1449
l1450:	addiu	$4,$5,1450
	la	$4,ext1+1451
l1452:	addiu	$4,$5,1452
	nop
	beq	$1,$2,l1449
	beq	$1,$2,l1450
	la	$4,ext6+1456
	lw	$3,57($sp)
	la	$4,ext8+1458
	beq	$1,$2,l1454
	lw	$3,60($sp)
	nop
	beq	$1,$2,l1457
	la	$4,ext13+1463
	nop
l1465:	addiu	$4,$5,1465
l1466:	addiu	$4,$5,1466
	beq	$1,$2,l1462
l1468:	addiu	$4,$5,1468
	nop
l1470:	addiu	$4,$5,1470
l1471:	addiu	$4,$5,1471
	beq	$1,$2,l1467
	la	$4,ext23+1473
	nop
	nop
	nop
	lw	$3,77($sp)
l1478:	addiu	$4,$5,1478
l1479:	addiu	$4,$5,1479
	lw	$3,80($sp)
	nop
l1482:	addiu	$4,$5,1482
	nop
	la	$4,ext34+1484
	la	$4,ext35+1485
	lw	$3,86($sp)
l1487:	addiu	$4,$5,1487
l1488:	addiu	$4,$5,1488
	nop
l1490:	addiu	$4,$5,1490
l1491:	addiu	$4,$5,1491
l1492:	addiu	$4,$5,1492
	.word	l1490,ext2
l1494:	addiu	$4,$5,1494
l1495:	addiu	$4,$5,1495
l1496:	addiu	$4,$5,1496
	beq	$1,$2,l1492
	.word	l1495,ext0
	beq	$1,$2,l1494
	nop
	nop
	nop
l1503:	addiu	$4,$5,1503
	beq	$1,$2,l1499
	nop
	nop
l1507:	addiu	$4,$5,1507
	beq	$1,$2,l1503
	beq	$1,$2,l1504
	.word	l1507,ext5
l1511:	addiu	$4,$5,1511
	beq	$1,$2,l1507
	.word	l1510,ext1
	nop
l1515:	addiu	$4,$5,1515
	la	$4,ext16+1516
	lw	$3,17($sp)
	nop
	beq	$1,$2,l1514
	nop
l1521:	addiu	$4,$5,1521
l1522:	addiu	$4,$5,1522
l1523:	addiu	$4,$5,1523
	la	$4,ext24+1524
l1525:	addiu	$4,$5,1525
l1526:	addiu	$4,$5,1526
l1527:	addiu	$4,$5,1527
l1528:	addiu	$4,$5,1528
	nop
	beq	$1,$2,l1525
	nop
	.word	l1529,ext6
l1533:	addiu	$4,$5,1533
	nop
l1535:	addiu	$4,$5,1535
	nop
l1537:	addiu	$4,$5,1537
l1538:	addiu	$4,$5,1538
	la	$4,ext39+1539
l1540:	addiu	$4,$5,1540
	.word	l1538,ext1
l1542:	addiu	$4,$5,1542
	nop
l1544:	addiu	$4,$5,1544
	la	$4,ext45+1545
l1546:	addiu	$4,$5,1546
l1547:	addiu	$4,$5,1547
	beq	$1,$2,l1543
	beq	$1,$2,l1544
	beq	$1,$2,l1545
	lw	$3,51($sp)
l1552:	addiu	$4,$5,1552
l1553:	addiu	$4,$5,1553
	lw	$3,54($sp)
l1555:	addiu	$4,$5,1555
	nop
	beq	$1,$2,l1552
	beq	$1,$2,l1553
l1559:	addiu	$4,$5,1559
l1560:	addiu	$4,$5,1560
l1561:	addiu	$4,$5,1561
	lw	$3,62($sp)
	lw	$3,63($sp)
	nop
	beq	$1,$2,l1560
	.word	l1563,ext5
	beq	$1,$2,l1562
l1568:	addiu	$4,$5,1568
	beq	$1,$2,l1564
	.word	l1567,ext2
	nop
	nop
	nop
	la	$4,ext24+1574
	la	$4,ext25+1575
	la	$4,ext26+1576
	beq	$1,$2,l1572
	lw	$3,78($sp)
	la	$4,ext29+1579
	nop
	beq	$1,$2,l1576
	beq	$1,$2,l1577
	nop
	lw	$3,84($sp)
	la	$4,ext35+1585
	la	$4,ext36+1586
	nop
	lw	$3,88($sp)
l1589:	addiu	$4,$5,1589
	beq	$1,$2,l1585
	lw	$3,91($sp)
l1592:	addiu	$4,$5,1592
	beq	$1,$2,l1588
	nop
l1595:	addiu	$4,$5,1595
	beq	$1,$2,l1591
	lw	$3,97($sp)
	nop
	lw	$3,99($sp)
	lw	$3,0($sp)
	beq	$1,$2,l1596
	beq	$1,$2,l1597
	lw	$3,3($sp)
	beq	$1,$2,l1599
	.word	l1602,ext2
l1606:	addiu	$4,$5,1606
	.word	l1604,ext4
	.word	l1605,ext5
	beq	$1,$2,l1604
l1610:	addiu	$4,$5,1610
	beq	$1,$2,l1606
	la	$4,ext12+1612
	.word	l1610,ext3
	nop
l1615:	addiu	$4,$5,1615
l1616:	addiu	$4,$5,1616
l1617:	addiu	$4,$5,1617
	nop
	lw	$3,19($sp)
l1620:	addiu	$4,$5,1620
	lw	$3,21($sp)
	nop
	lw	$3,23($sp)
l1624:	addiu	$4,$5,1624
	nop
	.word	l1623,ext2
l1627:	addiu	$4,$5,1627
	.word	l1625,ext4
	la	$4,ext29+1629
	la	$4,ext30+1630
	beq	$1,$2,l1626
l1632:	addiu	$4,$5,1632
	beq	$1,$2,l1628
	la	$4,ext34+1634
	beq	$1,$2,l1630
	nop
l1637:	addiu	$4,$5,1637
l1638:	addiu	$4,$5,1638
	nop
	lw	$3,40($sp)
	lw	$3,41($sp)
	lw	$3,42($sp)
l1643:	addiu	$4,$5,1643
	beq	$1,$2,l1639
l1645:	addiu	$4,$5,1645
l1646:	addiu	$4,$5,1646
	nop
	.word	l1645,ext3
	nop
l1650:	addiu	$4,$5,1650
	.word	l1648,ext6
	beq	$1,$2,l1647
	beq	$1,$2,l1648
	lw	$3,54($sp)
l1655:	addiu	$4,$5,1655
	beq	$1,$2,l1651
	la	$4,ext7+1657
	nop
	la	$4,ext9+1659
	beq	$1,$2,l1655
	lw	$3,61($sp)
	la	$4,ext12+1662
l1663:	addiu	$4,$5,1663
	la	$4,ext14+1664
l1665:	addiu	$4,$5,1665
l1666:	addiu	$4,$5,1666
	beq	$1,$2,l1662
l1668:	addiu	$4,$5,1668
	beq	$1,$2,l1664
	la	$4,ext20+1670
	nop
	.word	l1669,ext6
	.word	l1670,ext0
	nop
l1675:	addiu	$4,$5,1675
	beq	$1,$2,l1671
l1677:	addiu	$4,$5,1677
l1678:	addiu	$4,$5,1678
	la	$4,ext29+1679
	la	$4,ext30+1680
l1681:	addiu	$4,$5,1681
	nop
	nop
l1684:	addiu	$4,$5,1684
l1685:	addiu	$4,$5,1685
l1686:	addiu	$4,$5,1686
	.word	l1684,ext0
	nop
l1689:	addiu	$4,$5,1689
l1690:	addiu	$4,$5,1690
	la	$4,ext41+1691
	beq	$1,$2,l1687
l1693:	addiu	$4,$5,1693
l1694:	addiu	$4,$5,1694
l1695:	addiu	$4,$5,1695
l1696:	addiu	$4,$5,1696
l1697:	addiu	$4,$5,1697
	la	$4,ext48+1698
l1699:	addiu	$4,$5,1699
l1700:	addiu	$4,$5,1700
l1701:	addiu	$4,$5,1701
	nop
l1703:	addiu	$4,$5,1703
	la	$4,ext4+1704
	beq	$1,$2,l1700
	beq	$1,$2,l1701
	beq	$1,$2,l1702
l1708:	addiu	$4,$5,1708
l1709:	addiu	$4,$5,1709
	lw	$3,10($sp)
	.word	l1708,ext3
l1712:	addiu	$4,$5,1712
l1713:	addiu	$4,$5,1713
	nop
l1715:	addiu	$4,$5,1715
	.word	l1713,ext1
	nop
l1718:	addiu	$4,$5,1718
	nop
l1720:	addiu	$4,$5,1720
l1721:	addiu	$4,$5,1721
l1722:	addiu	$4,$5,1722
	beq	$1,$2,l1718
	la	$4,ext24+1724
	beq	$1,$2,l1720
	.word	l1723,ext4
	lw	$3,27($sp)
l1728:	addiu	$4,$5,1728
l1729:	addiu	$4,$5,1729
	.word	l1727,ext1
l1731:	addiu	$4,$5,1731
	nop
	nop
l1734:	addiu	$4,$5,1734
l1735:	addiu	$4,$5,1735
l1736:	addiu	$4,$5,1736
	beq	$1,$2,l1732
l1738:	addiu	$4,$5,1738
l1739:	addiu	$4,$5,1739
l1740:	addiu	$4,$5,1740
l1741:	addiu	$4,$5,1741
	beq	$1,$2,l1737
	beq	$1,$2,l1738
	nop
	lw	$3,45($sp)
	lw	$3,46($sp)
	nop
	beq	$1,$2,l1743
	beq	$1,$2,l1744
l1750:	addiu	$4,$5,1750
	nop
	nop
	nop
	lw	$3,54($sp)
l1755:	addiu	$4,$5,1755
l1756:	addiu	$4,$5,1756
	.word	l1754,ext0
	nop
	la	$4,ext9+1759
	nop
	nop
	.word	l1759,ext5
	beq	$1,$2,l1758
	beq	$1,$2,l1759
	beq	$1,$2,l1760
	beq	$1,$2,l1761
	beq	$1,$2,l1762
l1768:	addiu	$4,$5,1768
l1769:	addiu	$4,$5,1769
l1770:	addiu	$4,$5,1770
	la	$4,ext21+1771
	nop
	.word	l1770,ext2
l1774:	addiu	$4,$5,1774
	beq	$1,$2,l1770
	lw	$3,76($sp)
l1777:	addiu	$4,$5,1777
l1778:	addiu	$4,$5,1778
	lw	$3,79($sp)
l1780:	addiu	$4,$5,1780
	lw	$3,81($sp)
l1782:	addiu	$4,$5,1782
	nop
	beq	$1,$2,l1779
	beq	$1,$2,l1780
	la	$4,ext36+1786
	nop
	nop
	nop
	lw	$3,90($sp)
l1791:	addiu	$4,$5,1791
l1792:	addiu	$4,$5,1792
	la	$4,ext43+1793
	nop
	.word	l1792,ext3
l1796:	addiu	$4,$5,1796
	beq	$1,$2,l1792
	nop
	la	$4,ext49+1799
	nop
	nop
	.word	l1799,ext3
	lw	$3,3($sp)
	lw	$3,4($sp)
	beq	$1,$2,l1800
l1806:	addiu	$4,$5,1806
	nop
l1808:	addiu	$4,$5,1808
l1809:	addiu	$4,$5,1809
	lw	$3,10($sp)
	nop
l1812:	addiu	$4,$5,1812
l1813:	addiu	$4,$5,1813
	nop
	beq	$1,$2,l1810
	beq	$1,$2,l1811
	beq	$1,$2,l1812
l1818:	addiu	$4,$5,1818
	nop
	lw	$3,20($sp)
l1821:	addiu	$4,$5,1821
l1822:	addiu	$4,$5,1822
l1823:	addiu	$4,$5,1823
	beq	$1,$2,l1819
	nop
l1826:	addiu	$4,$5,1826
l1827:	addiu	$4,$5,1827
	beq	$1,$2,l1823
	la	$4,ext29+1829
	nop
	la	$4,ext31+1831
	nop
	la	$4,ext33+1833
	beq	$1,$2,l1829
	nop
	la	$4,ext36+1836
	beq	$1,$2,l1832
	la	$4,ext38+1838
	beq	$1,$2,l1834
	beq	$1,$2,l1835
l1841:	addiu	$4,$5,1841
l1842:	addiu	$4,$5,1842
	.word	l1840,ext2
l1844:	addiu	$4,$5,1844
l1845:	addiu	$4,$5,1845
l1846:	addiu	$4,$5,1846
	beq	$1,$2,l1842
l1848:	addiu	$4,$5,1848
	beq	$1,$2,l1844
	lw	$3,50($sp)
	lw	$3,51($sp)
	nop
l1853:	addiu	$4,$5,1853
	lw	$3,54($sp)
l1855:	addiu	$4,$5,1855
	beq	$1,$2,l1851
	la	$4,ext7+1857
	nop
	lw	$3,59($sp)
	nop
l1861:	addiu	$4,$5,1861
	beq	$1,$2,l1857
	beq	$1,$2,l1858
l1864:	addiu	$4,$5,1864
l1865:	addiu	$4,$5,1865
	beq	$1,$2,l1861
	la	$4,ext17+1867
l1868:	addiu	$4,$5,1868
l1869:	addiu	$4,$5,1869
	beq	$1,$2,l1865
	.word	l1868,ext2
	la	$4,ext22+1872
	nop
	lw	$3,74($sp)
	nop
	la	$4,ext26+1876
	beq	$1,$2,l1872
	beq	$1,$2,l1873
l1879:	addiu	$4,$5,1879
l1880:	addiu	$4,$5,1880
	lw	$3,81($sp)
	nop
l1883:	addiu	$4,$5,1883
l1884:	addiu	$4,$5,1884
	beq	$1,$2,l1880
	beq	$1,$2,l1881
	nop
l1888:	addiu	$4,$5,1888
	beq	$1,$2,l1884
	beq	$1,$2,l1885
	nop
l1892:	addiu	$4,$5,1892
	lw	$3,93($sp)
l1894:	addiu	$4,$5,1894
	beq	$1,$2,l1890
	nop
l1897:	addiu	$4,$5,1897
	beq	$1,$2,l1893
	lw	$3,99($sp)
	la	$4,ext0+1900
	la	$4,ext1+1901
	lw	$3,2($sp)
	lw	$3,3($sp)
	beq	$1,$2,l1899
	beq	$1,$2,l1900
	beq	$1,$2,l1901
	la	$4,ext7+1907
	la	$4,ext8+1908
	nop
	beq	$1,$2,l1905
	beq	$1,$2,l1906
	nop
	nop
l1914:	addiu	$4,$5,1914
	.word	l1912,ext4
l1916:	addiu	$4,$5,1916
	.word	l1914,ext6
l1918:	addiu	$4,$5,1918
	la	$4,ext19+1919
	la	$4,ext20+1920
	lw	$3,21($sp)
	nop
	.word	l1920,ext5
	la	$4,ext24+1924
	beq	$1,$2,l1920
l1926:	addiu	$4,$5,1926
	la	$4,ext27+1927
	la	$4,ext28+1928
	.word	l1926,ext4
l1930:	addiu	$4,$5,1930
	la	$4,ext31+1931
l1932:	addiu	$4,$5,1932
	.word	l1930,ext1
	nop
	beq	$1,$2,l1930
	lw	$3,36($sp)
	lw	$3,37($sp)
	beq	$1,$2,l1933
l1939:	addiu	$4,$5,1939
	.word	l1937,ext1
	beq	$1,$2,l1936
l1942:	addiu	$4,$5,1942
	beq	$1,$2,l1938
	nop
	nop
	la	$4,ext46+1946
	nop
l1948:	addiu	$4,$5,1948
	beq	$1,$2,l1944
l1950:	addiu	$4,$5,1950
l1951:	addiu	$4,$5,1951
	nop
l1953:	addiu	$4,$5,1953
	lw	$3,54($sp)
	la	$4,ext5+1955
	nop
	nop
l1958:	addiu	$4,$5,1958
l1959:	addiu	$4,$5,1959
	nop
	beq	$1,$2,l1956
l1962:	addiu	$4,$5,1962
	nop
	lw	$3,64($sp)
	beq	$1,$2,l1960
	la	$4,ext16+1966
	beq	$1,$2,l1962
	beq	$1,$2,l1963
	la	$4,ext19+1969
l1970:	addiu	$4,$5,1970
	lw	$3,71($sp)
	nop
	la	$4,ext23+1973
	.word	l1971,ext0
l1975:	addiu	$4,$5,1975
l1976:	addiu	$4,$5,1976
l1977:	addiu	$4,$5,1977
	nop
l1979:	addiu	$4,$5,1979
	beq	$1,$2,l1975
	lw	$3,81($sp)
	.word	l1979,ext1
	lw	$3,83($sp)
	beq	$1,$2,l1979
	nop
	beq	$1,$2,l1981
	nop
l1988:	addiu	$4,$5,1988
	.word	l1986,ext1
l1990:	addiu	$4,$5,1990
	beq	$1,$2,l1986
	beq	$1,$2,l1987
l1993:	addiu	$4,$5,1993
	beq	$1,$2,l1989
	nop
l1996:	addiu	$4,$5,1996
l1997:	addiu	$4,$5,1997
	nop
	beq	$1,$2,l1994
	beq	$1,$2,l1995
	nop
	.word	l1999,ext0
l2003:	addiu	$4,$5,2003
	la	$4,ext4+2004
l2005:	addiu	$4,$5,2005
	.word	l2003,ext4
	la	$4,ext7+2007
	.word	l2005,ext6
l2009:	addiu	$4,$5,2009
	nop
l2011:	addiu	$4,$5,2011
	nop
	beq	$1,$2,l2008
	nop
l2015:	addiu	$4,$5,2015
l2016:	addiu	$4,$5,2016
	beq	$1,$2,l2012
	nop
	beq	$1,$2,l2014
	la	$4,ext20+2020
l2021:	addiu	$4,$5,2021
	la	$4,ext22+2022
	beq	$1,$2,l2018
	nop
	.word	l2022,ext2
	beq	$1,$2,l2021
l2027:	addiu	$4,$5,2027
l2028:	addiu	$4,$5,2028
	nop
	lw	$3,30($sp)
l2031:	addiu	$4,$5,2031
	nop
l2033:	addiu	$4,$5,2033
	beq	$1,$2,l2029
	nop
l2036:	addiu	$4,$5,2036
l2037:	addiu	$4,$5,2037
l2038:	addiu	$4,$5,2038
l2039:	addiu	$4,$5,2039
	beq	$1,$2,l2035
	beq	$1,$2,l2036
l2042:	addiu	$4,$5,2042
l2043:	addiu	$4,$5,2043
	beq	$1,$2,l2039
	beq	$1,$2,l2040
	.word	l2043,ext2
	beq	$1,$2,l2042
	la	$4,ext48+2048
	beq	$1,$2,l2044
	.word	l2047,ext6
l2051:	addiu	$4,$5,2051
	beq	$1,$2,l2047
	beq	$1,$2,l2048
	beq	$1,$2,l2049
	la	$4,ext5+2055
	la	$4,ext6+2056
	beq	$1,$2,l2052
	nop
	nop
	la	$4,ext10+2060
	lw	$3,61($sp)
	.word	l2059,ext4
	beq	$1,$2,l2058
	la	$4,ext14+2064
	beq	$1,$2,l2060
	beq	$1,$2,l2061
	beq	$1,$2,l2062
	la	$4,ext18+2068
l2069:	addiu	$4,$5,2069
l2070:	addiu	$4,$5,2070
l2071:	addiu	$4,$5,2071
	la	$4,ext22+2072
l2073:	addiu	$4,$5,2073
	.word	l2071,ext2
	nop
	.word	l2073,ext4
	beq	$1,$2,l2072
	nop
	beq	$1,$2,l2074
	beq	$1,$2,l2075
	la	$4,ext31+2081
	lw	$3,82($sp)
	beq	$1,$2,l2078
	.word	l2081,ext5
	nop
l2086:	addiu	$4,$5,2086
l2087:	addiu	$4,$5,2087
	beq	$1,$2,l2083
	lw	$3,89($sp)
	lw	$3,90($sp)
l2091:	addiu	$4,$5,2091
	beq	$1,$2,l2087
	nop
	nop
	lw	$3,95($sp)
	.word	l2093,ext3
	nop
l2098:	addiu	$4,$5,2098
l2099:	addiu	$4,$5,2099
	lw	$3,0($sp)
	beq	$1,$2,l2096
	.word	l2099,ext2
l2103:	addiu	$4,$5,2103
	beq	$1,$2,l2099
	nop
l2106:	addiu	$4,$5,2106
	beq	$1,$2,l2102
l2108:	addiu	$4,$5,2108
	la	$4,ext9+2109
	.word	l2107,ext3
	nop
	.word	l2109,ext5
l2113:	addiu	$4,$5,2113
	beq	$1,$2,l2109
	la	$4,ext15+2115
	lw	$3,16($sp)
	.word	l2114,ext3
	nop
	nop
l2120:	addiu	$4,$5,2120
l2121:	addiu	$4,$5,2121
	nop
l2123:	addiu	$4,$5,2123
	nop
l2125:	addiu	$4,$5,2125
	la	$4,ext26+2126
l2127:	addiu	$4,$5,2127
l2128:	addiu	$4,$5,2128
	beq	$1,$2,l2124
	.word	l2127,ext2
	.word	l2128,ext3
	beq	$1,$2,l2127
l2133:	addiu	$4,$5,2133
	beq	$1,$2,l2129
l2135:	addiu	$4,$5,2135
l2136:	addiu	$4,$5,2136
	beq	$1,$2,l2132
	beq	$1,$2,l2133
	nop
l2140:	addiu	$4,$5,2140
	la	$4,ext41+2141
	la	$4,ext42+2142
l2143:	addiu	$4,$5,2143
	beq	$1,$2,l2139
l2145:	addiu	$4,$5,2145
	nop
	beq	$1,$2,l2142
l2148:	addiu	$4,$5,2148
	beq	$1,$2,l2144
	la	$4,ext0+2150
	nop
	.word	l2149,ext3
l2153:	addiu	$4,$5,2153
	nop
l2155:	addiu	$4,$5,2155
	lw	$3,56($sp)
l2157:	addiu	$4,$5,2157
	nop
l2159:	addiu	$4,$5,2159
	.word	l2157,ext4
	nop
	.word	l2159,ext6
l2163:	addiu	$4,$5,2163
	beq	$1,$2,l2159
l2165:	addiu	$4,$5,2165
	.word	l2163,ext3
	nop
	la	$4,ext18+2168
	lw	$3,69($sp)
	lw	$3,70($sp)
l2171:	addiu	$4,$5,2171
	beq	$1,$2,l2167
	beq	$1,$2,l2168
	.word	l2171,ext4
	beq	$1,$2,l2170
	beq	$1,$2,l2171
	la	$4,ext27+2177
l2178:	addiu	$4,$5,2178
l2179:	addiu	$4,$5,2179
l2180:	addiu	$4,$5,2180
l2181:	addiu	$4,$5,2181
	lw	$3,82($sp)
	beq	$1,$2,l2178
	lw	$3,84($sp)
	la	$4,ext35+2185
l2186:	addiu	$4,$5,2186
	nop
	nop
l2189:	addiu	$4,$5,2189
	beq	$1,$2,l2185
	.word	l2188,ext0
	beq	$1,$2,l2187
	nop
	lw	$3,94($sp)
	lw	$3,95($sp)
	nop
	.word	l2194,ext6
	la	$4,ext48+2198
l2199:	addiu	$4,$5,2199
	beq	$1,$2,l2195
	lw	$3,1($sp)
	la	$4,ext2+2202
	la	$4,ext3+2203
	beq	$1,$2,l2199
	nop
l2206:	addiu	$4,$5,2206
	lw	$3,7($sp)
	beq	$1,$2,l2203
l2209:	addiu	$4,$5,2209
l2210:	addiu	$4,$5,2210
l2211:	addiu	$4,$5,2211
l2212:	addiu	$4,$5,2212
	beq	$1,$2,l2208
l2214:	addiu	$4,$5,2214
l2215:	addiu	$4,$5,2215
	.word	l2213,ext4
	nop
	beq	$1,$2,l2213
	beq	$1,$2,l2214
	lw	$3,20($sp)
l2221:	addiu	$4,$5,2221
	la	$4,ext22+2222
	lw	$3,23($sp)
	nop
	lw	$3,25($sp)
	la	$4,ext26+2226
	beq	$1,$2,l2222
	nop
	la	$4,ext29+2229
	beq	$1,$2,l2225
	.word	l2228,ext5
	beq	$1,$2,l2227
l2233:	addiu	$4,$5,2233
	la	$4,ext34+2234
	nop
	beq	$1,$2,l2231
l2237:	addiu	$4,$5,2237
l2238:	addiu	$4,$5,2238
	nop
l2240:	addiu	$4,$5,2240
	lw	$3,41($sp)
l2242:	addiu	$4,$5,2242
	la	$4,ext43+2243
	nop
l2245:	addiu	$4,$5,2245
	beq	$1,$2,l2241
	lw	$3,47($sp)
	la	$4,ext48+2248
	la	$4,ext49+2249
	beq	$1,$2,l2245
l2251:	addiu	$4,$5,2251
	la	$4,ext2+2252
l2253:	addiu	$4,$5,2253
	lw	$3,54($sp)
	beq	$1,$2,l2250
l2256:	addiu	$4,$5,2256
	nop
	beq	$1,$2,l2253
	nop
	beq	$1,$2,l2255
	la	$4,ext11+2261
l2262:	addiu	$4,$5,2262
l2263:	addiu	$4,$5,2263
	.word	l2261,ext3
	beq	$1,$2,l2260
	la	$4,ext16+2266
l2267:	addiu	$4,$5,2267
	la	$4,ext18+2268
	lw	$3,69($sp)
	.word	l2267,ext2
	lw	$3,71($sp)
	beq	$1,$2,l2267
	lw	$3,73($sp)
	la	$4,ext24+2274
	beq	$1,$2,l2270
	lw	$3,76($sp)
	beq	$1,$2,l2272
l2278:	addiu	$4,$5,2278
l2279:	addiu	$4,$5,2279
	nop
	nop
	nop
l2283:	addiu	$4,$5,2283
	nop
	.word	l2282,ext3
	la	$4,ext36+2286
	beq	$1,$2,l2282
l2288:	addiu	$4,$5,2288
	nop
	nop
	nop
	beq	$1,$2,l2287
	.word	l2290,ext4
	nop
	la	$4,ext45+2295
l2296:	addiu	$4,$5,2296
	nop
	la	$4,ext48+2298
	.word	l2296,ext3
	lw	$3,0($sp)
l2301:	addiu	$4,$5,2301
	beq	$1,$2,l2297
l2303:	addiu	$4,$5,2303
l2304:	addiu	$4,$5,2304
	nop
	lw	$3,6($sp)
	la	$4,ext7+2307
l2308:	addiu	$4,$5,2308
	lw	$3,9($sp)
	lw	$3,10($sp)
	lw	$3,11($sp)
	lw	$3,12($sp)
	nop
	beq	$1,$2,l2309
	lw	$3,15($sp)
	la	$4,ext16+2316
	la	$4,ext17+2317
	lw	$3,18($sp)
l2319:	addiu	$4,$5,2319
l2320:	addiu	$4,$5,2320
l2321:	addiu	$4,$5,2321
l2322:	addiu	$4,$5,2322
	la	$4,ext23+2323
	beq	$1,$2,l2319
	.word	l2322,ext1
l2326:	addiu	$4,$5,2326
l2327:	addiu	$4,$5,2327
	nop
l2329:	addiu	$4,$5,2329
	beq	$1,$2,l2325
	lw	$3,31($sp)
	la	$4,ext32+2332
l2333:	addiu	$4,$5,2333
l2334:	addiu	$4,$5,2334
	la	$4,ext35+2335
l2336:	addiu	$4,$5,2336
	nop
l2338:	addiu	$4,$5,2338
	nop
l2340:	addiu	$4,$5,2340
	lw	$3,41($sp)
l2342:	addiu	$4,$5,2342
	beq	$1,$2,l2338
	beq	$1,$2,l2339
	nop
l2346:	addiu	$4,$5,2346
	.word	l2344,ext2
l2348:	addiu	$4,$5,2348
	lw	$3,49($sp)
	nop
	beq	$1,$2,l2346
	nop
	beq	$1,$2,l2348
	beq	$1,$2,l2349
	nop
	nop
	.word	l2354,ext5
l2358:	addiu	$4,$5,2358
	nop
	beq	$1,$2,l2355
	nop
	beq	$1,$2,l2357
l2363:	addiu	$4,$5,2363
l2364:	addiu	$4,$5,2364
	lw	$3,65($sp)
	nop
	la	$4,ext17+2367
l2368:	addiu	$4,$5,2368
	lw	$3,69($sp)
	nop
	.word	l2368,ext5
l2372:	addiu	$4,$5,2372
	beq	$1,$2,l2368
	.word	l2371,ext1
	.word	l2372,ext2
	nop
	nop
	.word	l2375,ext5
	lw	$3,79($sp)
	beq	$1,$2,l2375
l2381:	addiu	$4,$5,2381
	.word	l2379,ext2
	beq	$1,$2,l2378
	nop
l2385:	addiu	$4,$5,2385
	nop
	lw	$3,87($sp)
	nop
	.word	l2386,ext2
	beq	$1,$2,l2385
	la	$4,ext41+2391
l2392:	addiu	$4,$5,2392
l2393:	addiu	$4,$5,2393
	la	$4,ext44+2394
l2395:	addiu	$4,$5,2395
	beq	$1,$2,l2391
	lw	$3,97($sp)
	la	$4,ext48+2398
	nop
	beq	$1,$2,l2395
	la	$4,ext1+2401
	beq	$1,$2,l2397
	.word	l2400,ext2
	lw	$3,4($sp)
	nop
l2406:	addiu	$4,$5,2406
l2407:	addiu	$4,$5,2407
l2408:	addiu	$4,$5,2408
	lw	$3,9($sp)
	lw	$3,10($sp)
l2411:	addiu	$4,$5,2411
l2412:	addiu	$4,$5,2412
	la	$4,ext13+2413
l2414:	addiu	$4,$5,2414
	nop
l2416:	addiu	$4,$5,2416
	.word	l2414,ext2
l2418:	addiu	$4,$5,2418
	.word	l2416,ext4
	.word	l2417,ext5
	nop
	nop
l2423:	addiu	$4,$5,2423
	lw	$3,24($sp)
	nop
	.word	l2423,ext4
	beq	$1,$2,l2422
	.word	l2425,ext6
l2429:	addiu	$4,$5,2429
	nop
	beq	$1,$2,l2426
	nop
l2433:	addiu	$4,$5,2433
	la	$4,ext34+2434
l2435:	addiu	$4,$5,2435
	.word	l2433,ext0
	nop
	beq	$1,$2,l2433
	nop
l2440:	addiu	$4,$5,2440
l2441:	addiu	$4,$5,2441
	nop
	beq	$1,$2,l2438
l2444:	addiu	$4,$5,2444
	lw	$3,45($sp)
	nop
l2447:	addiu	$4,$5,2447
	lw	$3,48($sp)
	beq	$1,$2,l2444
l2450:	addiu	$4,$5,2450
l2451:	addiu	$4,$5,2451
l2452:	addiu	$4,$5,2452
	beq	$1,$2,l2448
	beq	$1,$2,l2449
	la	$4,ext5+2455
	lw	$3,56($sp)
	nop
	nop
l2459:	addiu	$4,$5,2459
	lw	$3,60($sp)
	nop
l2462:	addiu	$4,$5,2462
	lw	$3,63($sp)
	nop
	lw	$3,65($sp)
	.word	l2463,ext2
	beq	$1,$2,l2462
	nop
	nop
	beq	$1,$2,l2465
	beq	$1,$2,l2466
l2472:	addiu	$4,$5,2472
	beq	$1,$2,l2468
	nop
	.word	l2472,ext4
l2476:	addiu	$4,$5,2476
l2477:	addiu	$4,$5,2477
l2478:	addiu	$4,$5,2478
l2479:	addiu	$4,$5,2479
l2480:	addiu	$4,$5,2480
l2481:	addiu	$4,$5,2481
	la	$4,ext32+2482
	nop
	nop
	lw	$3,85($sp)
	beq	$1,$2,l2481
	nop
l2488:	addiu	$4,$5,2488
l2489:	addiu	$4,$5,2489
l2490:	addiu	$4,$5,2490
	.word	l2488,ext6
	.word	l2489,ext0
	beq	$1,$2,l2488
l2494:	addiu	$4,$5,2494
	lw	$3,95($sp)
	la	$4,ext46+2496
	.word	l2494,ext5
	beq	$1,$2,l2493
l2499:	addiu	$4,$5,2499
l2500:	addiu	$4,$5,2500
l2501:	addiu	$4,$5,2501
	la	$4,ext2+2502
	.word	l2500,ext4
	la	$4,ext4+2504
l2505:	addiu	$4,$5,2505
	nop
	beq	$1,$2,l2502
	la	$4,ext8+2508
l2509:	addiu	$4,$5,2509
l2510:	addiu	$4,$5,2510
l2511:	addiu	$4,$5,2511
	lw	$3,12($sp)
	nop
l2514:	addiu	$4,$5,2514
	beq	$1,$2,l2510
l2516:	addiu	$4,$5,2516
l2517:	addiu	$4,$5,2517
l2518:	addiu	$4,$5,2518
	.word	l2516,ext6
	nop
l2521:	addiu	$4,$5,2521
l2522:	addiu	$4,$5,2522
	beq	$1,$2,l2518
	beq	$1,$2,l2519
l2525:	addiu	$4,$5,2525
	nop
l2527:	addiu	$4,$5,2527
l2528:	addiu	$4,$5,2528
	nop
	lw	$3,30($sp)
	lw	$3,31($sp)
	lw	$3,32($sp)
l2533:	addiu	$4,$5,2533
	nop
l2535:	addiu	$4,$5,2535
l2536:	addiu	$4,$5,2536
	beq	$1,$2,l2532
	nop
	nop
l2540:	addiu	$4,$5,2540
l2541:	addiu	$4,$5,2541
l2542:	addiu	$4,$5,2542
l2543:	addiu	$4,$5,2543
	nop
l2545:	addiu	$4,$5,2545
	la	$4,ext46+2546
l2547:	addiu	$4,$5,2547
l2548:	addiu	$4,$5,2548
l2549:	addiu	$4,$5,2549
l2550:	addiu	$4,$5,2550
	la	$4,ext1+2551
	nop
	la	$4,ext3+2553
	la	$4,ext4+2554
l2555:	addiu	$4,$5,2555
l2556:	addiu	$4,$5,2556
	beq	$1,$2,l2552
	beq	$1,$2,l2553
	nop
l2560:	addiu	$4,$5,2560
l2561:	addiu	$4,$5,2561
l2562:	addiu	$4,$5,2562
	beq	$1,$2,l2558
l2564:	addiu	$4,$5,2564
	beq	$1,$2,l2560
	nop
	.word	l2564,ext5
	la	$4,ext18+2568
	nop
	nop
l2571:	addiu	$4,$5,2571
	lw	$3,72($sp)
l2573:	addiu	$4,$5,2573
	beq	$1,$2,l2569
	beq	$1,$2,l2570
l2576:	addiu	$4,$5,2576
l2577:	addiu	$4,$5,2577
l2578:	addiu	$4,$5,2578
	.word	l2576,ext3
	nop
	nop
l2582:	addiu	$4,$5,2582
	la	$4,ext33+2583
l2584:	addiu	$4,$5,2584
	la	$4,ext35+2585
	la	$4,ext36+2586
l2587:	addiu	$4,$5,2587
l2588:	addiu	$4,$5,2588
	beq	$1,$2,l2584
l2590:	addiu	$4,$5,2590
	nop
	nop
l2593:	addiu	$4,$5,2593
	nop
	nop
l2596:	addiu	$4,$5,2596
	la	$4,ext47+2597
	beq	$1,$2,l2593
l2599:	addiu	$4,$5,2599
	nop
	la	$4,ext1+2601
	nop
	nop
	nop
	lw	$3,5($sp)
	nop
l2607:	addiu	$4,$5,2607
	beq	$1,$2,l2603
	beq	$1,$2,l2604
	la	$4,ext10+2610
	beq	$1,$2,l2606
	nop
	la	$4,ext13+2613
	nop
	beq	$1,$2,l2610
	nop
	beq	$1,$2,l2612
	nop
	la	$4,ext19+2619
	beq	$1,$2,l2615
	lw	$3,21($sp)
l2622:	addiu	$4,$5,2622
	lw	$3,23($sp)
	la	$4,ext24+2624
	nop
l2626:	addiu	$4,$5,2626
	beq	$1,$2,l2622
	la	$4,ext28+2628
l2629:	addiu	$4,$5,2629
	.word	l2627,ext5
	nop
	lw	$3,32($sp)
	.word	l2630,ext1
	nop
	beq	$1,$2,l2630
	la	$4,ext36+2636
	nop
	lw	$3,38($sp)
l2639:	addiu	$4,$5,2639
	la	$4,ext40+2640
	.word	l2638,ext2
	nop
l2643:	addiu	$4,$5,2643
l2644:	addiu	$4,$5,2644
	lw	$3,45($sp)
	.word	l2643,ext0
	.word	l2644,ext1
	beq	$1,$2,l2643
	beq	$1,$2,l2644
	nop
l2651:	addiu	$4,$5,2651
l2652:	addiu	$4,$5,2652
l2653:	addiu	$4,$5,2653
l2654:	addiu	$4,$5,2654
	lw	$3,55($sp)
	lw	$3,56($sp)
l2657:	addiu	$4,$5,2657
	.word	l2655,ext5
l2659:	addiu	$4,$5,2659
	beq	$1,$2,l2655
	lw	$3,61($sp)
	.word	l2659,ext2
	beq	$1,$2,l2658
	nop
	beq	$1,$2,l2660
	lw	$3,66($sp)
	nop
	la	$4,ext18+2668
	la	$4,ext19+2669
	nop
l2671:	addiu	$4,$5,2671
l2672:	addiu	$4,$5,2672
l2673:	addiu	$4,$5,2673
	beq	$1,$2,l2669
	la	$4,ext25+2675
	lw	$3,76($sp)
	lw	$3,77($sp)
l2678:	addiu	$4,$5,2678
	nop
l2680:	addiu	$4,$5,2680
	nop
	beq	$1,$2,l2677
	nop
	.word	l2681,ext3
l2685:	addiu	$4,$5,2685
	la	$4,ext36+2686
	beq	$1,$2,l2682
	nop
l2689:	addiu	$4,$5,2689
	beq	$1,$2,l2685
l2691:	addiu	$4,$5,2691
l2692:	addiu	$4,$5,2692
	la	$4,ext43+2693
	lw	$3,94($sp)
l2695:	addiu	$4,$5,2695
	nop
l2697:	addiu	$4,$5,2697
	nop
	lw	$3,99($sp)
	nop
	beq	$1,$2,l2696
	nop
	lw	$3,3($sp)
	.word	l2701,ext2
	beq	$1,$2,l2700
	la	$4,ext6+2706
l2707:	addiu	$4,$5,2707
	beq	$1,$2,l2703
	nop
l2710:	addiu	$4,$5,2710
	nop
	.word	l2709,ext3
l2713:	addiu	$4,$5,2713
	beq	$1,$2,l2709
	nop
	la	$4,ext16+2716
	la	$4,ext17+2717
	la	$4,ext18+2718
l2719:	addiu	$4,$5,2719
	nop
	.word	l2718,ext5
l2722:	addiu	$4,$5,2722
	beq	$1,$2,l2718
	.word	l2721,ext1
	nop
	la	$4,ext26+2726
l2727:	addiu	$4,$5,2727
	beq	$1,$2,l2723
	la	$4,ext29+2729
	nop
	.word	l2728,ext1
l2732:	addiu	$4,$5,2732
l2733:	addiu	$4,$5,2733
	lw	$3,34($sp)
l2735:	addiu	$4,$5,2735
	nop
l2737:	addiu	$4,$5,2737
	nop
	nop
l2740:	addiu	$4,$5,2740
l2741:	addiu	$4,$5,2741
	nop
l2743:	addiu	$4,$5,2743
l2744:	addiu	$4,$5,2744
	beq	$1,$2,l2740
l2746:	addiu	$4,$5,2746
l2747:	addiu	$4,$5,2747
	la	$4,ext48+2748
	lw	$3,49($sp)
	.word	l2747,ext6
l2751:	addiu	$4,$5,2751
l2752:	addiu	$4,$5,2752
	beq	$1,$2,l2748
	.word	l2751,ext3
l2755:	addiu	$4,$5,2755
	la	$4,ext6+2756
l2757:	addiu	$4,$5,2757
	nop
	nop
	nop
	beq	$1,$2,l2756
l2762:	addiu	$4,$5,2762
	nop
	beq	$1,$2,l2759
	beq	$1,$2,l2760
	beq	$1,$2,l2761
	.word	l2764,ext2
	.word	l2765,ext3
	beq	$1,$2,l2764
l2770:	addiu	$4,$5,2770
l2771:	addiu	$4,$5,2771
l2772:	addiu	$4,$5,2772
	nop
	nop
l2775:	addiu	$4,$5,2775
	la	$4,ext26+2776
	nop
	la	$4,ext28+2778
	nop
l2780:	addiu	$4,$5,2780
	.word	l2778,ext2
	nop
l2783:	addiu	$4,$5,2783
l2784:	addiu	$4,$5,2784
	nop
l2786:	addiu	$4,$5,2786
	lw	$3,87($sp)
	nop
	.word	l2786,ext3
	.word	l2787,ext4
l2791:	addiu	$4,$5,2791
	nop
l2793:	addiu	$4,$5,2793
	beq	$1,$2,l2789
	beq	$1,$2,l2790
	.word	l2793,ext3
l2797:	addiu	$4,$5,2797
l2798:	addiu	$4,$5,2798
	beq	$1,$2,l2794
l2800:	addiu	$4,$5,2800
	nop
	beq	$1,$2,l2797
	la	$4,ext3+2803
	beq	$1,$2,l2799
	nop
	nop
	nop
l2808:	addiu	$4,$5,2808
	lw	$3,9($sp)
	.word	l2807,ext3
	nop
	la	$4,ext12+2812
	beq	$1,$2,l2808
l2814:	addiu	$4,$5,2814
l2815:	addiu	$4,$5,2815
l2816:	addiu	$4,$5,2816
l2817:	addiu	$4,$5,2817
	.word	l2815,ext4
	beq	$1,$2,l2814
	la	$4,ext20+2820
l2821:	addiu	$4,$5,2821
	nop
	nop
l2824:	addiu	$4,$5,2824
	beq	$1,$2,l2820
l2826:	addiu	$4,$5,2826
	beq	$1,$2,l2822
l2828:	addiu	$4,$5,2828
	.word	l2826,ext1
	beq	$1,$2,l2825
	lw	$3,31($sp)
l2832:	addiu	$4,$5,2832
	.word	l2830,ext5
	lw	$3,34($sp)
l2835:	addiu	$4,$5,2835
	.word	l2833,ext1
	nop
	nop
	lw	$3,39($sp)
	beq	$1,$2,l2835
	la	$4,ext41+2841
	.word	l2839,ext0
	beq	$1,$2,l2838
	nop
	.word	l2842,ext3
	lw	$3,46($sp)
	.word	l2844,ext5
l2848:	addiu	$4,$5,2848
	nop
	beq	$1,$2,l2845
	lw	$3,51($sp)
	lw	$3,52($sp)
	beq	$1,$2,l2848
	.word	l2851,ext5
	nop
	nop
l2857:	addiu	$4,$5,2857
	nop
	.word	l2856,ext3
	la	$4,ext10+2860
	.word	l2858,ext5
	beq	$1,$2,l2857
	beq	$1,$2,l2858
l2864:	addiu	$4,$5,2864
	nop
	nop
	la	$4,ext17+2867
	lw	$3,68($sp)
	nop
l2870:	addiu	$4,$5,2870
	la	$4,ext21+2871
	.word	l2869,ext2
	la	$4,ext23+2873
	nop
l2875:	addiu	$4,$5,2875
	lw	$3,76($sp)
	.word	l2874,ext0
	beq	$1,$2,l2873
	nop
	beq	$1,$2,l2875
l2881:	addiu	$4,$5,2881
l2882:	addiu	$4,$5,2882
	beq	$1,$2,l2878
	nop
	nop
	nop
	lw	$3,87($sp)
	la	$4,ext38+2888
	lw	$3,89($sp)
	lw	$3,90($sp)
	nop
	beq	$1,$2,l2887
	beq	$1,$2,l2888
	.word	l2891,ext3
	nop
	.word	l2893,ext5
l2897:	addiu	$4,$5,2897
	lw	$3,98($sp)
l2899:	addiu	$4,$5,2899
l2900:	addiu	$4,$5,2900
l2901:	addiu	$4,$5,2901
l2902:	addiu	$4,$5,2902
l2903:	addiu	$4,$5,2903
	lw	$3,4($sp)
	.word	l2902,ext0
l2906:	addiu	$4,$5,2906
	nop
	beq	$1,$2,l2903
	.word	l2906,ext4
l2910:	addiu	$4,$5,2910
l2911:	addiu	$4,$5,2911
	nop
l2913:	addiu	$4,$5,2913
l2914:	addiu	$4,$5,2914
	lw	$3,15($sp)
l2916:	addiu	$4,$5,2916
	beq	$1,$2,l2912
	nop
l2919:	addiu	$4,$5,2919
	nop
	nop
	nop
	lw	$3,23($sp)
	nop
l2925:	addiu	$4,$5,2925
	la	$4,ext26+2926
	nop
	nop
l2929:	addiu	$4,$5,2929
	nop
	beq	$1,$2,l2926
	la	$4,ext32+2932
	.word	l2930,ext0
	lw	$3,34($sp)
	beq	$1,$2,l2930
	nop
	nop
	nop
l2939:	addiu	$4,$5,2939
l2940:	addiu	$4,$5,2940
	la	$4,ext41+2941
l2942:	addiu	$4,$5,2942
l2943:	addiu	$4,$5,2943
	nop
l2945:	addiu	$4,$5,2945
l2946:	addiu	$4,$5,2946
	beq	$1,$2,l2942
	nop
	nop
	.word	l2947,ext3
	beq	$1,$2,l2946
l2952:	addiu	$4,$5,2952
	nop
l2954:	addiu	$4,$5,2954
	lw	$3,55($sp)
	.word	l2953,ext2
	la	$4,ext7+2957
	nop
	nop
	beq	$1,$2,l2955
	.word	l2958,ext0
l2962:	addiu	$4,$5,2962
	beq	$1,$2,l2958
	lw	$3,64($sp)
l2965:	addiu	$4,$5,2965
	beq	$1,$2,l2961
	.word	l2964,ext6
l2968:	addiu	$4,$5,2968
	nop
l2970:	addiu	$4,$5,2970
l2971:	addiu	$4,$5,2971
	lw	$3,72($sp)
l2973:	addiu	$4,$5,2973
	nop
	beq	$1,$2,l2970
l2976:	addiu	$4,$5,2976
	lw	$3,77($sp)
	beq	$1,$2,l2973
	lw	$3,79($sp)
l2980:	addiu	$4,$5,2980
l2981:	addiu	$4,$5,2981
l2982:	addiu	$4,$5,2982
	la	$4,ext33+2983
l2984:	addiu	$4,$5,2984
l2985:	addiu	$4,$5,2985
	nop
l2987:	addiu	$4,$5,2987
	beq	$1,$2,l2983
	nop
	nop
	.word	l2988,ext2
l2992:	addiu	$4,$5,2992
	.word	l2990,ext4
l2994:	addiu	$4,$5,2994
	.word	l2992,ext6
l2996:	addiu	$4,$5,2996
l2997:	addiu	$4,$5,2997
	beq	$1,$2,l2993
l2999:	addiu	$4,$5,2999
	lw	$3,0($sp)
	nop
	lw	$3,2($sp)
	.word	l3000,ext0
l3004:	addiu	$4,$5,4
l3005:	addiu	$4,$5,5
	nop
	beq	$1,$2,l3002
	.word	l3005,ext5
	la	$4,ext9+3009
l3010:	addiu	$4,$5,10
l3011:	addiu	$4,$5,11
	nop
	nop
	la	$4,ext14+3014
l3015:	addiu	$4,$5,15
l3016:	addiu	$4,$5,16
	nop
	.word	l3015,ext1
	lw	$3,19($sp)
l3020:	addiu	$4,$5,20
	nop
l3022:	addiu	$4,$5,22
	lw	$3,23($sp)
	lw	$3,24($sp)
	beq	$1,$2,l3020
	nop
l3027:	addiu	$4,$5,27
	nop
	nop
	beq	$1,$2,l3025
	beq	$1,$2,l3026
	.word	l3029,ext1
	beq	$1,$2,l3028
	la	$4,ext34+3034
	lw	$3,35($sp)
	nop
	.word	l3034,ext6
l3038:	addiu	$4,$5,38
	beq	$1,$2,l3034
l3040:	addiu	$4,$5,40
	nop
	nop
l3043:	addiu	$4,$5,43
	beq	$1,$2,l3039
	beq	$1,$2,l3040
l3046:	addiu	$4,$5,46
l3047:	addiu	$4,$5,47
	la	$4,ext48+3048
	nop
l3050:	addiu	$4,$5,50
	.word	l3048,ext6
	.word	l3049,ext0
	la	$4,ext3+3053
	nop
	beq	$1,$2,l3050
	lw	$3,56($sp)
l3057:	addiu	$4,$5,57
l3058:	addiu	$4,$5,58
	la	$4,ext9+3059
	nop
	beq	$1,$2,l3056
	nop
	beq	$1,$2,l3058
	beq	$1,$2,l3059
	.word	l3062,ext6
	nop
	nop
	lw	$3,68($sp)
l3069:	addiu	$4,$5,69
	beq	$1,$2,l3065
	la	$4,ext21+3071
l3072:	addiu	$4,$5,72
l3073:	addiu	$4,$5,73
	.word	l3071,ext1
l3075:	addiu	$4,$5,75
	lw	$3,76($sp)
	beq	$1,$2,l3072
l3078:	addiu	$4,$5,78
	beq	$1,$2,l3074
	beq	$1,$2,l3075
l3081:	addiu	$4,$5,81
	beq	$1,$2,l3077
	nop
	la	$4,ext34+3084
	beq	$1,$2,l3080
l3086:	addiu	$4,$5,86
l3087:	addiu	$4,$5,87
	.word	l3085,ext1
	beq	$1,$2,l3084
l3090:	addiu	$4,$5,90
	beq	$1,$2,l3086
	lw	$3,92($sp)
	nop
	nop
	beq	$1,$2,l3090
l3096:	addiu	$4,$5,96
	nop
l3098:	addiu	$4,$5,98
	la	$4,ext49+3099
	nop
	beq	$1,$2,l3096
	la	$4,ext2+3102
	beq	$1,$2,l3098
	beq	$1,$2,l3099
l3105:	addiu	$4,$5,105
	lw	$3,6($sp)
	.word	l3104,ext6
l3108:	addiu	$4,$5,108
l3109:	addiu	$4,$5,109
l3110:	addiu	$4,$5,110
	beq	$1,$2,l3106
	beq	$1,$2,l3107
	.word	l3110,ext5
	la	$4,ext14+3114
l3115:	addiu	$4,$5,115
l3116:	addiu	$4,$5,116
	beq	$1,$2,l3112
l3118:	addiu	$4,$5,118
	nop
	.word	l3117,ext5
	nop
	lw	$3,22($sp)
l3123:	addiu	$4,$5,123
	.word	l3121,ext2
l3125:	addiu	$4,$5,125
l3126:	addiu	$4,$5,126
l3127:	addiu	$4,$5,127
	beq	$1,$2,l3123
	nop
	lw	$3,30($sp)
	lw	$3,31($sp)
	beq	$1,$2,l3127
	beq	$1,$2,l3128
	nop
	nop
	beq	$1,$2,l3131
	la	$4,ext37+3137
	beq	$1,$2,l3133
l3139:	addiu	$4,$5,139
	la	$4,ext40+3140
l3141:	addiu	$4,$5,141
	.word	l3139,ext6
	beq	$1,$2,l3138
	lw	$3,44($sp)
	.word	l3142,ext2
l3146:	addiu	$4,$5,146
	nop
	nop
	beq	$1,$2,l3144
l3150:	addiu	$4,$5,150
	lw	$3,51($sp)
	lw	$3,52($sp)
l3153:	addiu	$4,$5,153
	.word	l3151,ext4
l3155:	addiu	$4,$5,155
l3156:	addiu	$4,$5,156
l3157:	addiu	$4,$5,157
	lw	$3,58($sp)
	.word	l3156,ext2
	lw	$3,60($sp)
	beq	$1,$2,l3156
l3162:	addiu	$4,$5,162
l3163:	addiu	$4,$5,163
l3164:	addiu	$4,$5,164
l3165:	addiu	$4,$5,165
l3166:	addiu	$4,$5,166
l3167:	addiu	$4,$5,167
	beq	$1,$2,l3163
l3169:	addiu	$4,$5,169
	la	$4,ext20+3170
l3171:	addiu	$4,$5,171
	beq	$1,$2,l3167
l3173:	addiu	$4,$5,173
l3174:	addiu	$4,$5,174
	lw	$3,75($sp)
l3176:	addiu	$4,$5,176
	.word	l3174,ext6
	lw	$3,78($sp)
	lw	$3,79($sp)
	la	$4,ext30+3180
	.word	l3178,ext3
l3182:	addiu	$4,$5,182
	beq	$1,$2,l3178
l3184:	addiu	$4,$5,184
l3185:	addiu	$4,$5,185
	beq	$1,$2,l3181
	lw	$3,87($sp)
	nop
	nop
l3190:	addiu	$4,$5,190
	nop
	beq	$1,$2,l3187
	beq	$1,$2,l3188
l3194:	addiu	$4,$5,194
l3195:	addiu	$4,$5,195
	beq	$1,$2,l3191
	la	$4,ext47+3197
	nop
	lw	$3,99($sp)
l3200:	addiu	$4,$5,200
	la	$4,ext1+3201
	nop
l3203:	addiu	$4,$5,203
l3204:	addiu	$4,$5,204
l3205:	addiu	$4,$5,205
	nop
l3207:	addiu	$4,$5,207
	lw	$3,8($sp)
	beq	$1,$2,l3204
	.word	l3207,ext4
	la	$4,ext11+3211
l3212:	addiu	$4,$5,212
	nop
	la	$4,ext14+3214
l3215:	addiu	$4,$5,215
l3216:	addiu	$4,$5,216
l3217:	addiu	$4,$5,217
	beq	$1,$2,l3213
l3219:	addiu	$4,$5,219
	lw	$3,20($sp)
	lw	$3,21($sp)
	beq	$1,$2,l3217
l3223:	addiu	$4,$5,223
	lw	$3,24($sp)
	beq	$1,$2,l3220
	.word	l3223,ext6
	nop
	.word	l3225,ext1
	nop
	beq	$1,$2,l3225
	nop
	beq	$1,$2,l3227
	nop
	lw	$3,34($sp)
l3235:	addiu	$4,$5,235
l3236:	addiu	$4,$5,236
	nop
	beq	$1,$2,l3233
l3239:	addiu	$4,$5,239
	la	$4,ext40+3240
l3241:	addiu	$4,$5,241
l3242:	addiu	$4,$5,242
l3243:	addiu	$4,$5,243
	.word	l3241,ext3
l3245:	addiu	$4,$5,245
	nop
l3247:	addiu	$4,$5,247
	beq	$1,$2,l3243
l3249:	addiu	$4,$5,249
	lw	$3,50($sp)
	lw	$3,51($sp)
	.word	l3249,ext4
	nop
	nop
	beq	$1,$2,l3250
	beq	$1,$2,l3251
	lw	$3,57($sp)
	beq	$1,$2,l3253
l3259:	addiu	$4,$5,259
	beq	$1,$2,l3255
	beq	$1,$2,l3256
	nop
l3263:	addiu	$4,$5,263
	.word	l3261,ext2
	.word	l3262,ext3
	nop
	la	$4,ext17+3267
	.word	l3265,ext6
l3269:	addiu	$4,$5,269
	nop
l3271:	addiu	$4,$5,271
	lw	$3,72($sp)
l3273:	addiu	$4,$5,273
l3274:	addiu	$4,$5,274
	lw	$3,75($sp)
	beq	$1,$2,l3271
	lw	$3,77($sp)
l3278:	addiu	$4,$5,278
l3279:	addiu	$4,$5,279
	beq	$1,$2,l3275
	la	$4,ext31+3281
	nop
	nop
	beq	$1,$2,l3279
	nop
	la	$4,ext36+3286
l3287:	addiu	$4,$5,287
	la	$4,ext38+3288
	lw	$3,89($sp)
	.word	l3287,ext0
l3291:	addiu	$4,$5,291
	nop
	la	$4,ext43+3293
l3294:	addiu	$4,$5,294
l3295:	addiu	$4,$5,295
	nop
l3297:	addiu	$4,$5,297
	beq	$1,$2,l3293
	lw	$3,99($sp)
l3300:	addiu	$4,$5,300
	.word	l3298,ext4
	la	$4,ext2+3302
l3303:	addiu	$4,$5,303
	nop
l3305:	addiu	$4,$5,305
l3306:	addiu	$4,$5,306
	.word	l3304,ext3
	lw	$3,8($sp)
l3309:	addiu	$4,$5,309
	beq	$1,$2,l3305
	nop
l3312:	addiu	$4,$5,312
l3313:	addiu	$4,$5,313
	beq	$1,$2,l3309
l3315:	addiu	$4,$5,315
	lw	$3,16($sp)
l3317:	addiu	$4,$5,317
l3318:	addiu	$4,$5,318
	lw	$3,19($sp)
	nop
	la	$4,ext21+3321
	nop
	nop
	.word	l3321,ext6
	la	$4,ext25+3325
	beq	$1,$2,l3321
l3327:	addiu	$4,$5,327
	la	$4,ext28+3328
l3329:	addiu	$4,$5,329
	la	$4,ext30+3330
	beq	$1,$2,l3326
	la	$4,ext32+3332
	la	$4,ext33+3333
	la	$4,ext34+3334
	nop
	la	$4,ext36+3336
l3337:	addiu	$4,$5,337
	nop
	.word	l3336,ext0
	beq	$1,$2,l3335
	beq	$1,$2,l3336
	la	$4,ext42+3342
	beq	$1,$2,l3338
	lw	$3,44($sp)
	nop
l3346:	addiu	$4,$5,346
	nop
	nop
	nop
	beq	$1,$2,l3345
	lw	$3,51($sp)
	beq	$1,$2,l3347
	beq	$1,$2,l3348
l3354:	addiu	$4,$5,354
l3355:	addiu	$4,$5,355
	beq	$1,$2,l3351
l3357:	addiu	$4,$5,357
l3358:	addiu	$4,$5,358
	lw	$3,59($sp)
l3360:	addiu	$4,$5,360
	nop
l3362:	addiu	$4,$5,362
l3363:	addiu	$4,$5,363
	beq	$1,$2,l3359
l3365:	addiu	$4,$5,365
	nop
	beq	$1,$2,l3362
l3368:	addiu	$4,$5,368
l3369:	addiu	$4,$5,369
	lw	$3,70($sp)
	beq	$1,$2,l3366
l3372:	addiu	$4,$5,372
l3373:	addiu	$4,$5,373
l3374:	addiu	$4,$5,374
	.word	l3372,ext1
	beq	$1,$2,l3371
l3377:	addiu	$4,$5,377
l3378:	addiu	$4,$5,378
	la	$4,ext29+3379
	.word	l3377,ext6
	nop
	nop
l3383:	addiu	$4,$5,383
	beq	$1,$2,l3379
	beq	$1,$2,l3380
	la	$4,ext36+3386
	beq	$1,$2,l3382
	nop
	la	$4,ext39+3389
	beq	$1,$2,l3385
	nop
	la	$4,ext42+3392
l3393:	addiu	$4,$5,393
	lw	$3,94($sp)
	nop
	lw	$3,96($sp)
l3397:	addiu	$4,$5,397
	nop
l3399:	addiu	$4,$5,399
	nop
l3401:	addiu	$4,$5,401
	nop
l3403:	addiu	$4,$5,403
l3404:	addiu	$4,$5,404
l3405:	addiu	$4,$5,405
	la	$4,ext6+3406
	lw	$3,7($sp)
	la	$4,ext8+3408
l3409:	addiu	$4,$5,409
	nop
	nop
	beq	$1,$2,l3407
l3413:	addiu	$4,$5,413
	beq	$1,$2,l3409
	nop
	nop
l3417:	addiu	$4,$5,417
l3418:	addiu	$4,$5,418
	nop
	beq	$1,$2,l3415
	lw	$3,21($sp)
	nop
	nop
	nop
	lw	$3,25($sp)
	nop
l3427:	addiu	$4,$5,427
	nop
l3429:	addiu	$4,$5,429
l3430:	addiu	$4,$5,430
	.word	l3428,ext1
	nop
	.word	l3430,ext3
	lw	$3,34($sp)
l3435:	addiu	$4,$5,435
	la	$4,ext36+3436
l3437:	addiu	$4,$5,437
	la	$4,ext38+3438
	beq	$1,$2,l3434
l3440:	addiu	$4,$5,440
	la	$4,ext41+3441
	.word	l3439,ext5
	.word	l3440,ext6
l3444:	addiu	$4,$5,444
	nop
	nop
	beq	$1,$2,l3442
	nop
l3449:	addiu	$4,$5,449
	beq	$1,$2,l3445
	nop
l3452:	addiu	$4,$5,452
	beq	$1,$2,l3448
l3454:	addiu	$4,$5,454
l3455:	addiu	$4,$5,455
	beq	$1,$2,l3451
	nop
	lw	$3,58($sp)
l3459:	addiu	$4,$5,459
	.word	l3457,ext2
	.word	l3458,ext3
	beq	$1,$2,l3457
l3463:	addiu	$4,$5,463
	.word	l3461,ext6
	nop
l3466:	addiu	$4,$5,466
	beq	$1,$2,l3462
	beq	$1,$2,l3463
	nop
l3470:	addiu	$4,$5,470
l3471:	addiu	$4,$5,471
l3472:	addiu	$4,$5,472
	beq	$1,$2,l3468
	nop
l3475:	addiu	$4,$5,475
	.word	l3473,ext4
	la	$4,ext27+3477
	nop
	nop
	.word	l3477,ext1
l3481:	addiu	$4,$5,481
	nop
l3483:	addiu	$4,$5,483
	nop
	beq	$1,$2,l3480
l3486:	addiu	$4,$5,486
	nop
	beq	$1,$2,l3483
	beq	$1,$2,l3484
	beq	$1,$2,l3485
	beq	$1,$2,l3486
l3492:	addiu	$4,$5,492
	la	$4,ext43+3493
	beq	$1,$2,l3489
l3495:	addiu	$4,$5,495
l3496:	addiu	$4,$5,496
l3497:	addiu	$4,$5,497
	.word	l3495,ext5
	.word	l3496,ext6
	nop
l3501:	addiu	$4,$5,501
	nop
	nop
	beq	$1,$2,l3499
	nop
	nop
	nop
	la	$4,ext8+3508
	nop
l3510:	addiu	$4,$5,510
l3511:	addiu	$4,$5,511
l3512:	addiu	$4,$5,512
	lw	$3,13($sp)
	nop
l3515:	addiu	$4,$5,515
l3516:	addiu	$4,$5,516
	nop
	nop
l3519:	addiu	$4,$5,519
l3520:	addiu	$4,$5,520
l3521:	addiu	$4,$5,521
l3522:	addiu	$4,$5,522
l3523:	addiu	$4,$5,523
l3524:	addiu	$4,$5,524
	nop
l3526:	addiu	$4,$5,526
	beq	$1,$2,l3522
	.word	l3525,ext0
	.word	l3526,ext1
	beq	$1,$2,l3525
l3531:	addiu	$4,$5,531
	beq	$1,$2,l3527
	beq	$1,$2,l3528
	beq	$1,$2,l3529
l3535:	addiu	$4,$5,535
	beq	$1,$2,l3531
	nop
l3538:	addiu	$4,$5,538
l3539:	addiu	$4,$5,539
	nop
	beq	$1,$2,l3536
	.word	l3539,ext0
l3543:	addiu	$4,$5,543
	nop
l3545:	addiu	$4,$5,545
	.word	l3543,ext4
l3547:	addiu	$4,$5,547
	.word	l3545,ext6
	nop
	.word	l3547,ext1
	nop
l3552:	addiu	$4,$5,552
	nop
	lw	$3,54($sp)
l3555:	addiu	$4,$5,555
l3556:	addiu	$4,$5,556
l3557:	addiu	$4,$5,557
	nop
	beq	$1,$2,l3554
	beq	$1,$2,l3555
l3561:	addiu	$4,$5,561
	nop
	la	$4,ext13+3563
l3564:	addiu	$4,$5,564
	.word	l3562,ext2
	la	$4,ext16+3566
	.word	l3564,ext4
	.word	l3565,ext5
	beq	$1,$2,l3564
	beq	$1,$2,l3565
	nop
l3572:	addiu	$4,$5,572
l3573:	addiu	$4,$5,573
	nop
	lw	$3,75($sp)
	nop
	lw	$3,77($sp)
	nop
	beq	$1,$2,l3574
l3580:	addiu	$4,$5,580
	lw	$3,81($sp)
l3582:	addiu	$4,$5,582
	beq	$1,$2,l3578
	beq	$1,$2,l3579
	beq	$1,$2,l3580
	la	$4,ext36+3586
	la	$4,ext37+3587
l3588:	addiu	$4,$5,588
	nop
	beq	$1,$2,l3585
	.word	l3588,ext0
	beq	$1,$2,l3587
l3593:	addiu	$4,$5,593
	beq	$1,$2,l3589
l3595:	addiu	$4,$5,595
	beq	$1,$2,l3591
	lw	$3,97($sp)
	lw	$3,98($sp)
l3599:	addiu	$4,$5,599
	.word	l3597,ext2
	lw	$3,1($sp)
l3602:	addiu	$4,$5,602
	la	$4,ext3+3603
l3604:	addiu	$4,$5,604
	lw	$3,5($sp)
l3606:	addiu	$4,$5,606
	la	$4,ext7+3607
	nop
	.word	l3606,ext4
	la	$4,ext10+3610
	la	$4,ext11+3611
l3612:	addiu	$4,$5,612
	beq	$1,$2,l3608
l3614:	addiu	$4,$5,614
	beq	$1,$2,l3610
	nop
	la	$4,ext17+3617
	.word	l3615,ext6
	nop
	la	$4,ext20+3620
l3621:	addiu	$4,$5,621
	nop
	la	$4,ext23+3623
	beq	$1,$2,l3619
l3625:	addiu	$4,$5,625
	.word	l3623,ext0
	nop
	la	$4,ext28+3628
l3629:	addiu	$4,$5,629
	.word	l3627,ext4
l3631:	addiu	$4,$5,631
	beq	$1,$2,l3627
l3633:	addiu	$4,$5,633
	la	$4,ext34+3634
	lw	$3,35($sp)
	la	$4,ext36+3636
l3637:	addiu	$4,$5,637
l3638:	addiu	$4,$5,638
l3639:	addiu	$4,$5,639
	la	$4,ext40+3640
	nop
	lw	$3,42($sp)
	nop
l3644:	addiu	$4,$5,644
l3645:	addiu	$4,$5,645
	la	$4,ext46+3646
l3647:	addiu	$4,$5,647
	beq	$1,$2,l3643
	.word	l3646,ext2
l3650:	addiu	$4,$5,650
	nop
	beq	$1,$2,l3647
	la	$4,ext3+3653
l3654:	addiu	$4,$5,654
l3655:	addiu	$4,$5,655
	lw	$3,56($sp)
l3657:	addiu	$4,$5,657
	lw	$3,58($sp)
	beq	$1,$2,l3654
	beq	$1,$2,l3655
	nop
	nop
	beq	$1,$2,l3658
	beq	$1,$2,l3659
l3665:	addiu	$4,$5,665
l3666:	addiu	$4,$5,666
	nop
	lw	$3,68($sp)
	.word	l3666,ext1
	beq	$1,$2,l3665
l3671:	addiu	$4,$5,671
	lw	$3,72($sp)
l3673:	addiu	$4,$5,673
	nop
	nop
	nop
l3677:	addiu	$4,$5,677
l3678:	addiu	$4,$5,678
	nop
	beq	$1,$2,l3675
	la	$4,ext31+3681
	.word	l3679,ext0
l3683:	addiu	$4,$5,683
	beq	$1,$2,l3679
l3685:	addiu	$4,$5,685
l3686:	addiu	$4,$5,686
	nop
	.word	l3685,ext6
	lw	$3,89($sp)
l3690:	addiu	$4,$5,690
l3691:	addiu	$4,$5,691
	nop
	nop
	lw	$3,94($sp)
	nop
	beq	$1,$2,l3691
	nop
	.word	l3695,ext2
l3699:	addiu	$4,$5,699
	nop
l3701:	addiu	$4,$5,701
l3702:	addiu	$4,$5,702
	beq	$1,$2,l3698
	nop
	beq	$1,$2,l3700
l3706:	addiu	$4,$5,706
	.word	l3704,ext4
	lw	$3,8($sp)
l3709:	addiu	$4,$5,709
	lw	$3,10($sp)
	beq	$1,$2,l3706
	beq	$1,$2,l3707
	nop
	nop
	nop
	.word	l3713,ext6
	beq	$1,$2,l3712
	beq	$1,$2,l3713
l3719:	addiu	$4,$5,719
l3720:	addiu	$4,$5,720
	la	$4,ext21+3721
l3722:	addiu	$4,$5,722
	la	$4,ext23+3723
l3724:	addiu	$4,$5,724
	la	$4,ext25+3725
	nop
	beq	$1,$2,l3722
	nop
	beq	$1,$2,l3724
l3730:	addiu	$4,$5,730
	.word	l3728,ext0
	beq	$1,$2,l3727
	lw	$3,33($sp)
	la	$4,ext34+3734
	beq	$1,$2,l3730
	beq	$1,$2,l3731
l3737:	addiu	$4,$5,737
	nop
l3739:	addiu	$4,$5,739
	beq	$1,$2,l3735
	nop
	nop
	nop
	lw	$3,44($sp)
l3745:	addiu	$4,$5,745
	nop
l3747:	addiu	$4,$5,747
	nop
	beq	$1,$2,l3744
	lw	$3,50($sp)
	nop
	la	$4,ext2+3752
	nop
	nop
	la	$4,ext5+3755
	nop
l3757:	addiu	$4,$5,757
l3758:	addiu	$4,$5,758
	.word	l3756,ext0
	nop
	beq	$1,$2,l3756
l3762:	addiu	$4,$5,762
	beq	$1,$2,l3758
l3764:	addiu	$4,$5,764
l3765:	addiu	$4,$5,765
l3766:	addiu	$4,$5,766
	lw	$3,67($sp)
	beq	$1,$2,l3763
	.word	l3766,ext3
l3770:	addiu	$4,$5,770
	lw	$3,71($sp)
l3772:	addiu	$4,$5,772
l3773:	addiu	$4,$5,773
l3774:	addiu	$4,$5,774
	.word	l3772,ext2
l3776:	addiu	$4,$5,776
	lw	$3,77($sp)
	lw	$3,78($sp)
	la	$4,ext29+3779
	lw	$3,80($sp)
	lw	$3,81($sp)
l3782:	addiu	$4,$5,782
	.word	l3780,ext3
	la	$4,ext34+3784
	nop
l3786:	addiu	$4,$5,786
l3787:	addiu	$4,$5,787
	lw	$3,88($sp)
	beq	$1,$2,l3784
	nop
	beq	$1,$2,l3786
	beq	$1,$2,l3787
	beq	$1,$2,l3788
	la	$4,ext44+3794
l3795:	addiu	$4,$5,795
	nop
l3797:	addiu	$4,$5,797
	nop
	nop
	beq	$1,$2,l3795
	nop
	nop
l3803:	addiu	$4,$5,803
	nop
	beq	$1,$2,l3800
	beq	$1,$2,l3801
	nop
l3808:	addiu	$4,$5,808
l3809:	addiu	$4,$5,809
	nop
l3811:	addiu	$4,$5,811
	lw	$3,12($sp)
	la	$4,ext13+3813
	beq	$1,$2,l3809
	nop
	nop
l3817:	addiu	$4,$5,817
	lw	$3,18($sp)
	nop
	beq	$1,$2,l3815
l3821:	addiu	$4,$5,821
	la	$4,ext22+3822
l3823:	addiu	$4,$5,823
	beq	$1,$2,l3819
	beq	$1,$2,l3820
l3826:	addiu	$4,$5,826
	la	$4,ext27+3827
	nop
	beq	$1,$2,l3824
	la	$4,ext30+3830
l3831:	addiu	$4,$5,831
l3832:	addiu	$4,$5,832
	beq	$1,$2,l3828
l3834:	addiu	$4,$5,834
	lw	$3,35($sp)
l3836:	addiu	$4,$5,836
	beq	$1,$2,l3832
	la	$4,ext38+3838
	.word	l3836,ext3
l3840:	addiu	$4,$5,840
	nop
l3842:	addiu	$4,$5,842
	nop
	nop
	nop
	nop
l3847:	addiu	$4,$5,847
	beq	$1,$2,l3843
	la	$4,ext49+3849
	beq	$1,$2,l3845
	lw	$3,51($sp)
	nop
l3853:	addiu	$4,$5,853
	beq	$1,$2,l3849
	nop
	beq	$1,$2,l3851
l3857:	addiu	$4,$5,857
	.word	l3855,ext1
l3859:	addiu	$4,$5,859
	la	$4,ext10+3860
l3861:	addiu	$4,$5,861
	la	$4,ext12+3862
	nop
	beq	$1,$2,l3859
	beq	$1,$2,l3860
	.word	l3863,ext2
	la	$4,ext17+3867
	beq	$1,$2,l3863
l3869:	addiu	$4,$5,869
	lw	$3,70($sp)
	nop
l3872:	addiu	$4,$5,872
	beq	$1,$2,l3868
	lw	$3,74($sp)
l3875:	addiu	$4,$5,875
	nop
l3877:	addiu	$4,$5,877
l3878:	addiu	$4,$5,878
	beq	$1,$2,l3874
l3880:	addiu	$4,$5,880
	nop
	la	$4,ext32+3882
	beq	$1,$2,l3878
	lw	$3,84($sp)
	.word	l3882,ext0
	la	$4,ext36+3886
	lw	$3,87($sp)
	lw	$3,88($sp)
	beq	$1,$2,l3884
l3890:	addiu	$4,$5,890
l3891:	addiu	$4,$5,891
	lw	$3,92($sp)
	beq	$1,$2,l3888
	nop
l3895:	addiu	$4,$5,895
	.word	l3893,ext4
	beq	$1,$2,l3892
l3898:	addiu	$4,$5,898
	beq	$1,$2,l3894
	lw	$3,0($sp)
	lw	$3,1($sp)
	beq	$1,$2,l3897
l3903:	addiu	$4,$5,903
l3904:	addiu	$4,$5,904
	la	$4,ext5+3905
	lw	$3,6($sp)
	nop
	beq	$1,$2,l3903
	beq	$1,$2,l3904
	.word	l3907,ext4
	lw	$3,11($sp)
	.word	l3909,ext6
l3913:	addiu	$4,$5,913
	nop
	beq	$1,$2,l3910
	lw	$3,16($sp)
l3917:	addiu	$4,$5,917
l3918:	addiu	$4,$5,918
l3919:	addiu	$4,$5,919
l3920:	addiu	$4,$5,920
l3921:	addiu	$4,$5,921
	nop
	la	$4,ext23+3923
l3924:	addiu	$4,$5,924
	nop
	beq	$1,$2,l3921
	lw	$3,27($sp)
	lw	$3,28($sp)
	beq	$1,$2,l3924
	nop
	nop
	beq	$1,$2,l3927
	beq	$1,$2,l3928
	beq	$1,$2,l3929
	nop
	la	$4,ext36+3936
l3937:	addiu	$4,$5,937
l3938:	addiu	$4,$5,938
	lw	$3,39($sp)
l3940:	addiu	$4,$5,940
	.word	l3938,ext0
	la	$4,ext42+3942
l3943:	addiu	$4,$5,943
l3944:	addiu	$4,$5,944
	lw	$3,45($sp)
l3946:	addiu	$4,$5,946
	nop
	la	$4,ext48+3948
	beq	$1,$2,l3944
	nop
	lw	$3,51($sp)
	lw	$3,52($sp)
	.word	l3950,ext5
	beq	$1,$2,l3949
l3955:	addiu	$4,$5,955
l3956:	addiu	$4,$5,956
	nop
	lw	$3,58($sp)
l3959:	addiu	$4,$5,959
l3960:	addiu	$4,$5,960
l3961:	addiu	$4,$5,961
l3962:	addiu	$4,$5,962
	lw	$3,63($sp)
	nop
	la	$4,ext15+3965
	beq	$1,$2,l3961
	nop
l3968:	addiu	$4,$5,968
	nop
	lw	$3,70($sp)
l3971:	addiu	$4,$5,971
	.word	l3969,ext3
l3973:	addiu	$4,$5,973
	la	$4,ext24+3974
	beq	$1,$2,l3970
l3976:	addiu	$4,$5,976
	nop
l3978:	addiu	$4,$5,978
	beq	$1,$2,l3974
	lw	$3,80($sp)
l3981:	addiu	$4,$5,981
l3982:	addiu	$4,$5,982
	beq	$1,$2,l3978
	beq	$1,$2,l3979
	nop
	la	$4,ext36+3986
	nop
l3988:	addiu	$4,$5,988
	nop
	nop
	nop
l3992:	addiu	$4,$5,992
l3993:	addiu	$4,$5,993
	.word	l3991,ext4
	beq	$1,$2,l3990
	lw	$3,96($sp)
l3997:	addiu	$4,$5,997
	nop
	beq	$1,$2,l3994
	nop
l4001:	addiu	$4,$5,1001
l4002:	addiu	$4,$5,1002
	beq	$1,$2,l3998
	beq	$1,$2,l3999
l4005:	addiu	$4,$5,1005
	nop
	la	$4,ext7+4007
	nop
	la	$4,ext9+4009
	.word	l4007,ext6
	lw	$3,11($sp)
l4012:	addiu	$4,$5,1012
	lw	$3,13($sp)
	.word	l4011,ext3
	.word	l4012,ext4
	beq	$1,$2,l4011
l4017:	addiu	$4,$5,1017
	nop
	nop
l4020:	addiu	$4,$5,1020
l4021:	addiu	$4,$5,1021
	beq	$1,$2,l4017
	.word	l4020,ext5
	beq	$1,$2,l4019
	nop
	nop
	la	$4,ext27+4027
	lw	$3,28($sp)
	lw	$3,29($sp)
	beq	$1,$2,l4025
l4031:	addiu	$4,$5,1031
	nop
l4033:	addiu	$4,$5,1033
	nop
	la	$4,ext35+4035
	.word	l4033,ext4
	.word	l4034,ext5
	nop
	nop
	beq	$1,$2,l4035
	nop
	nop
	lw	$3,43($sp)
l4044:	addiu	$4,$5,1044
	nop
	.word	l4043,ext0
	beq	$1,$2,l4042
	beq	$1,$2,l4043
	nop
	lw	$3,50($sp)
	beq	$1,$2,l4046
	nop
	nop
	lw	$3,54($sp)
	nop
	la	$4,ext6+4056
	beq	$1,$2,l4052
	.word	l4055,ext5
	.word	l4056,ext6
	nop
	beq	$1,$2,l4056
	nop
	lw	$3,63($sp)
	.word	l4061,ext4
	nop
	beq	$1,$2,l4061
	nop
	nop
	nop
	la	$4,ext20+4070
l4071:	addiu	$4,$5,1071
l4072:	addiu	$4,$5,1072
l4073:	addiu	$4,$5,1073
l4074:	addiu	$4,$5,1074
	beq	$1,$2,l4070
	la	$4,ext26+4076
	nop
l4078:	addiu	$4,$5,1078
	nop
	la	$4,ext30+4080
	nop
	nop
	beq	$1,$2,l4078
	.word	l4081,ext3
	.word	l4082,ext4
	beq	$1,$2,l4081
	nop
	nop
l4089:	addiu	$4,$5,1089
	nop
	beq	$1,$2,l4086
	nop
l4093:	addiu	$4,$5,1093
	nop
	la	$4,ext45+4095
l4096:	addiu	$4,$5,1096
	beq	$1,$2,l4092
	nop
	beq	$1,$2,l4094
	beq	$1,$2,l4095
	nop
	nop
l4103:	addiu	$4,$5,1103
	la	$4,ext4+4104
	beq	$1,$2,l4100
l4106:	addiu	$4,$5,1106
l4107:	addiu	$4,$5,1107
l4108:	addiu	$4,$5,1108
l4109:	addiu	$4,$5,1109
	beq	$1,$2,l4105
l4111:	addiu	$4,$5,1111
	.word	l4109,ext3
l4113:	addiu	$4,$5,1113
l4114:	addiu	$4,$5,1114
	nop
	la	$4,ext16+4116
l4117:	addiu	$4,$5,1117
	nop
l4119:	addiu	$4,$5,1119
	beq	$1,$2,l4115
l4121:	addiu	$4,$5,1121
	beq	$1,$2,l4117
	beq	$1,$2,l4118
	nop
	beq	$1,$2,l4120
	nop
	nop
l4128:	addiu	$4,$5,1128
l4129:	addiu	$4,$5,1129
	nop
l4131:	addiu	$4,$5,1131
	beq	$1,$2,l4127
	lw	$3,33($sp)
	beq	$1,$2,l4129
	nop
l4136:	addiu	$4,$5,1136
l4137:	addiu	$4,$5,1137
l4138:	addiu	$4,$5,1138
l4139:	addiu	$4,$5,1139
	nop
l4141:	addiu	$4,$5,1141
	la	$4,ext42+4142
l4143:	addiu	$4,$5,1143
	.word	l4141,ext0
l4145:	addiu	$4,$5,1145
	.word	l4143,ext2
	la	$4,ext47+4147
	nop
l4149:	addiu	$4,$5,1149
	la	$4,ext0+4150
	nop
	la	$4,ext2+4152
	beq	$1,$2,l4148
	nop
	nop
	.word	l4153,ext5
	beq	$1,$2,l4152
	beq	$1,$2,l4153
l4159:	addiu	$4,$5,1159
	nop
l4161:	addiu	$4,$5,1161
l4162:	addiu	$4,$5,1162
	lw	$3,63($sp)
	nop
	nop
	lw	$3,66($sp)
	nop
	beq	$1,$2,l4163
	la	$4,ext19+4169
	.word	l4167,ext5
l4171:	addiu	$4,$5,1171
	.word	l4169,ext0
	beq	$1,$2,l4168
l4174:	addiu	$4,$5,1174
	beq	$1,$2,l4170
	.word	l4173,ext4
	.word	l4174,ext5
	lw	$3,78($sp)
	.word	l4176,ext0
	beq	$1,$2,l4175
	beq	$1,$2,l4176
	beq	$1,$2,l4177
	beq	$1,$2,l4178
	beq	$1,$2,l4179
	nop
	.word	l4183,ext0
l4187:	addiu	$4,$5,1187
l4188:	addiu	$4,$5,1188
	beq	$1,$2,l4184
	lw	$3,90($sp)
	lw	$3,91($sp)
	beq	$1,$2,l4187
	la	$4,ext43+4193
	lw	$3,94($sp)
l4195:	addiu	$4,$5,1195
	nop
	beq	$1,$2,l4192
l4198:	addiu	$4,$5,1198
l4199:	addiu	$4,$5,1199
	lw	$3,0($sp)
	beq	$1,$2,l4196
	nop
	nop
l4204:	addiu	$4,$5,1204
	.word	l4202,ext5
	lw	$3,6($sp)
	la	$4,ext7+4207
	nop
l4209:	addiu	$4,$5,1209
	beq	$1,$2,l4205
	beq	$1,$2,l4206
l4212:	addiu	$4,$5,1212
	lw	$3,13($sp)
	nop
	beq	$1,$2,l4210
l4216:	addiu	$4,$5,1216
l4217:	addiu	$4,$5,1217
	.word	l4215,ext4
	beq	$1,$2,l4214
l4220:	addiu	$4,$5,1220
l4221:	addiu	$4,$5,1221
	la	$4,ext22+4222
	beq	$1,$2,l4218
l4224:	addiu	$4,$5,1224
	beq	$1,$2,l4220
l4226:	addiu	$4,$5,1226
	nop
	beq	$1,$2,l4223
	beq	$1,$2,l4224
	la	$4,ext30+4230
	beq	$1,$2,l4226
	nop
l4233:	addiu	$4,$5,1233
	beq	$1,$2,l4229
l4235:	addiu	$4,$5,1235
l4236:	addiu	$4,$5,1236
	.word	l4234,ext2
	beq	$1,$2,l4233
	.word	l4236,ext4
	beq	$1,$2,l4235
l4241:	addiu	$4,$5,1241
l4242:	addiu	$4,$5,1242
l4243:	addiu	$4,$5,1243
	la	$4,ext44+4244
	beq	$1,$2,l4240
l4246:	addiu	$4,$5,1246
	beq	$1,$2,l4242
	beq	$1,$2,l4243
	nop
	nop
	nop
	.word	l4249,ext3
l4253:	addiu	$4,$5,1253
	beq	$1,$2,l4249
	nop
l4256:	addiu	$4,$5,1256
	.word	l4254,ext1
l4258:	addiu	$4,$5,1258
	nop
l4260:	addiu	$4,$5,1260
l4261:	addiu	$4,$5,1261
	nop
l4263:	addiu	$4,$5,1263
	nop
l4265:	addiu	$4,$5,1265
l4266:	addiu	$4,$5,1266
l4267:	addiu	$4,$5,1267
l4268:	addiu	$4,$5,1268
	beq	$1,$2,l4264
	beq	$1,$2,l4265
	beq	$1,$2,l4266
l4272:	addiu	$4,$5,1272
	nop
	nop
	lw	$3,75($sp)
l4276:	addiu	$4,$5,1276
l4277:	addiu	$4,$5,1277
	beq	$1,$2,l4273
l4279:	addiu	$4,$5,1279
l4280:	addiu	$4,$5,1280
l4281:	addiu	$4,$5,1281
	.word	l4279,ext5
	lw	$3,83($sp)
l4284:	addiu	$4,$5,1284
	nop
	lw	$3,86($sp)
	.word	l4284,ext3
	lw	$3,88($sp)
	beq	$1,$2,l4284
	beq	$1,$2,l4285
	beq	$1,$2,l4286
l4292:	addiu	$4,$5,1292
	nop
	beq	$1,$2,l4289
l4295:	addiu	$4,$5,1295
l4296:	addiu	$4,$5,1296
	beq	$1,$2,l4292
	.word	l4295,ext0
	beq	$1,$2,l4294
	beq	$1,$2,l4295
	nop
l4302:	addiu	$4,$5,1302
l4303:	addiu	$4,$5,1303
	nop
	beq	$1,$2,l4300
	beq	$1,$2,l4301
l4307:	addiu	$4,$5,1307
	la	$4,ext8+4308
	.word	l4306,ext4
	nop
l4311:	addiu	$4,$5,1311
	la	$4,ext12+4312
	nop
	nop
l4315:	addiu	$4,$5,1315
l4316:	addiu	$4,$5,1316
	nop
	beq	$1,$2,l4313
	beq	$1,$2,l4314
	.word	l4317,ext1
l4321:	addiu	$4,$5,1321
l4322:	addiu	$4,$5,1322
	la	$4,ext23+4323
	lw	$3,24($sp)
	nop
l4326:	addiu	$4,$5,1326
	lw	$3,27($sp)
l4328:	addiu	$4,$5,1328
	la	$4,ext29+4329
	lw	$3,30($sp)
	beq	$1,$2,l4326
	beq	$1,$2,l4327
	beq	$1,$2,l4328
	nop
	nop
	beq	$1,$2,l4331
	.word	l4334,ext4
	beq	$1,$2,l4333
	beq	$1,$2,l4334
	lw	$3,40($sp)
	lw	$3,41($sp)
	beq	$1,$2,l4337
	beq	$1,$2,l4338
	nop
	beq	$1,$2,l4340
	lw	$3,46($sp)
l4347:	addiu	$4,$5,1347
	nop
l4349:	addiu	$4,$5,1349
	.word	l4347,ext3
l4351:	addiu	$4,$5,1351
	lw	$3,52($sp)
l4353:	addiu	$4,$5,1353
	beq	$1,$2,l4349
l4355:	addiu	$4,$5,1355
	beq	$1,$2,l4351
	lw	$3,57($sp)
l4358:	addiu	$4,$5,1358
	la	$4,ext9+4359
	beq	$1,$2,l4355
	nop
	beq	$1,$2,l4357
l4363:	addiu	$4,$5,1363
l4364:	addiu	$4,$5,1364
	nop
	beq	$1,$2,l4361
	beq	$1,$2,l4362
	beq	$1,$2,l4363
l4369:	addiu	$4,$5,1369
l4370:	addiu	$4,$5,1370
	la	$4,ext21+4371
l4372:	addiu	$4,$5,1372
l4373:	addiu	$4,$5,1373
l4374:	addiu	$4,$5,1374
l4375:	addiu	$4,$5,1375
	nop
l4377:	addiu	$4,$5,1377
l4378:	addiu	$4,$5,1378
	nop
	beq	$1,$2,l4375
	nop
	.word	l4379,ext0
	beq	$1,$2,l4378
	beq	$1,$2,l4379
l4385:	addiu	$4,$5,1385
	beq	$1,$2,l4381
l4387:	addiu	$4,$5,1387
	beq	$1,$2,l4383
	nop
	lw	$3,90($sp)
	nop
	.word	l4389,ext3
	nop
l4394:	addiu	$4,$5,1394
	la	$4,ext45+4395
	nop
	.word	l4394,ext1
	nop
	beq	$1,$2,l4394
l4400:	addiu	$4,$5,1400
	la	$4,ext1+4401
	la	$4,ext2+4402
	.word	l4400,ext0
	beq	$1,$2,l4399
	nop
	nop
	.word	l4404,ext4
	.word	l4405,ext5
	nop
l4410:	addiu	$4,$5,1410
	beq	$1,$2,l4406
	beq	$1,$2,l4407
	beq	$1,$2,l4408
	lw	$3,14($sp)
	beq	$1,$2,l4410
	beq	$1,$2,l4411
l4417:	addiu	$4,$5,1417
l4418:	addiu	$4,$5,1418
	beq	$1,$2,l4414
	beq	$1,$2,l4415
l4421:	addiu	$4,$5,1421
l4422:	addiu	$4,$5,1422
l4423:	addiu	$4,$5,1423
l4424:	addiu	$4,$5,1424
	beq	$1,$2,l4420
l4426:	addiu	$4,$5,1426
	beq	$1,$2,l4422
	.word	l4425,ext4
l4429:	addiu	$4,$5,1429
	lw	$3,30($sp)
	.word	l4428,ext0
	nop
	nop
l4434:	addiu	$4,$5,1434
l4435:	addiu	$4,$5,1435
	lw	$3,36($sp)
	la	$4,ext37+4437
	nop
	la	$4,ext39+4439
	nop
l4441:	addiu	$4,$5,1441
	beq	$1,$2,l4437
l4443:	addiu	$4,$5,1443
l4444:	addiu	$4,$5,1444
l4445:	addiu	$4,$5,1445
	nop
	beq	$1,$2,l4442
	.word	l4445,ext3
	.word	l4446,ext4
	nop
	beq	$1,$2,l4446
	.word	l4449,ext0
	beq	$1,$2,l4448
	nop
	lw	$3,55($sp)
	nop
	nop
	beq	$1,$2,l4453
	beq	$1,$2,l4454
l4460:	addiu	$4,$5,1460
	nop
	lw	$3,62($sp)
l4463:	addiu	$4,$5,1463
	lw	$3,64($sp)
	nop
	nop
	nop
	beq	$1,$2,l4463
l4469:	addiu	$4,$5,1469
l4470:	addiu	$4,$5,1470
l4471:	addiu	$4,$5,1471
l4472:	addiu	$4,$5,1472
	lw	$3,73($sp)
l4474:	addiu	$4,$5,1474
	nop
	lw	$3,76($sp)
	nop
l4478:	addiu	$4,$5,1478
	la	$4,ext29+4479
	nop
l4481:	addiu	$4,$5,1481
l4482:	addiu	$4,$5,1482
l4483:	addiu	$4,$5,1483
l4484:	addiu	$4,$5,1484
l4485:	addiu	$4,$5,1485
l4486:	addiu	$4,$5,1486
l4487:	addiu	$4,$5,1487
	beq	$1,$2,l4483
	beq	$1,$2,l4484
	beq	$1,$2,l4485
	la	$4,ext41+4491
	.word	l4489,ext5
	la	$4,ext43+4493
	nop
	nop
	nop
	la	$4,ext47+4497
l4498:	addiu	$4,$5,1498
	beq	$1,$2,l4494
	beq	$1,$2,l4495
	la	$4,ext1+4501
	nop
	lw	$3,3($sp)
	nop
l4505:	addiu	$4,$5,1505
	lw	$3,6($sp)
l4507:	addiu	$4,$5,1507
l4508:	addiu	$4,$5,1508
l4509:	addiu	$4,$5,1509
	beq	$1,$2,l4505
l4511:	addiu	$4,$5,1511
	beq	$1,$2,l4507
l4513:	addiu	$4,$5,1513
l4514:	addiu	$4,$5,1514
l4515:	addiu	$4,$5,1515
	.word	l4513,ext1
	beq	$1,$2,l4512
	.word	l4515,ext3
	nop
	beq	$1,$2,l4515
	la	$4,ext21+4521
l4522:	addiu	$4,$5,1522
	beq	$1,$2,l4518
	.word	l4521,ext2
	.word	l4522,ext3
l4526:	addiu	$4,$5,1526
l4527:	addiu	$4,$5,1527
	beq	$1,$2,l4523
	beq	$1,$2,l4524
	lw	$3,30($sp)
	nop
l4532:	addiu	$4,$5,1532
l4533:	addiu	$4,$5,1533
l4534:	addiu	$4,$5,1534
	beq	$1,$2,l4530
	beq	$1,$2,l4531
l4537:	addiu	$4,$5,1537
	nop
	beq	$1,$2,l4534
l4540:	addiu	$4,$5,1540
l4541:	addiu	$4,$5,1541
	nop
	lw	$3,43($sp)
	nop
l4545:	addiu	$4,$5,1545
l4546:	addiu	$4,$5,1546
	beq	$1,$2,l4542
	beq	$1,$2,l4543
l4549:	addiu	$4,$5,1549
l4550:	addiu	$4,$5,1550
l4551:	addiu	$4,$5,1551
l4552:	addiu	$4,$5,1552
l4553:	addiu	$4,$5,1553
l4554:	addiu	$4,$5,1554
	beq	$1,$2,l4550
	lw	$3,56($sp)
	nop
	la	$4,ext8+4558
	beq	$1,$2,l4554
	beq	$1,$2,l4555
l4561:	addiu	$4,$5,1561
	lw	$3,62($sp)
	beq	$1,$2,l4558
	lw	$3,64($sp)
	beq	$1,$2,l4560
l4566:	addiu	$4,$5,1566
	beq	$1,$2,l4562
l4568:	addiu	$4,$5,1568
l4569:	addiu	$4,$5,1569
	nop
l4571:	addiu	$4,$5,1571
	la	$4,ext22+4572
	nop
	beq	$1,$2,l4569
	beq	$1,$2,l4570
l4576:	addiu	$4,$5,1576
l4577:	addiu	$4,$5,1577
	nop
	beq	$1,$2,l4574
	beq	$1,$2,l4575
l4581:	addiu	$4,$5,1581
	.word	l4579,ext4
l4583:	addiu	$4,$5,1583
	beq	$1,$2,l4579
	.word	l4582,ext0
	nop
	nop
l4588:	addiu	$4,$5,1588
l4589:	addiu	$4,$5,1589
l4590:	addiu	$4,$5,1590
	beq	$1,$2,l4586
	beq	$1,$2,l4587
l4593:	addiu	$4,$5,1593
l4594:	addiu	$4,$5,1594
	beq	$1,$2,l4590
	beq	$1,$2,l4591
l4597:	addiu	$4,$5,1597
	nop
l4599:	addiu	$4,$5,1599
	beq	$1,$2,l4595
	beq	$1,$2,l4596
	beq	$1,$2,l4597
	lw	$3,3($sp)
	la	$4,ext4+4604
	lw	$3,5($sp)
	.word	l4603,ext0
l4607:	addiu	$4,$5,1607
	nop
	la	$4,ext9+4609
	.word	l4607,ext4
l4611:	addiu	$4,$5,1611
	beq	$1,$2,l4607
	.word	l4610,ext0
	beq	$1,$2,l4609
	la	$4,ext15+4615
	nop
	la	$4,ext17+4617
	la	$4,ext18+4618
	lw	$3,19($sp)
	nop
l4621:	addiu	$4,$5,1621
	nop
	.word	l4620,ext3
	beq	$1,$2,l4619
l4625:	addiu	$4,$5,1625
l4626:	addiu	$4,$5,1626
	beq	$1,$2,l4622
	.word	l4625,ext1
	beq	$1,$2,l4624
l4630:	addiu	$4,$5,1630
l4631:	addiu	$4,$5,1631
	nop
l4633:	addiu	$4,$5,1633
	nop
	nop
	lw	$3,36($sp)
	lw	$3,37($sp)
	nop
	nop
	.word	l4637,ext6
	.word	l4638,ext0
	nop
l4643:	addiu	$4,$5,1643
	beq	$1,$2,l4639
	.word	l4642,ext4
	lw	$3,46($sp)
	beq	$1,$2,l4642
	nop
l4649:	addiu	$4,$5,1649
l4650:	addiu	$4,$5,1650
l4651:	addiu	$4,$5,1651
	beq	$1,$2,l4647
	nop
	nop
	.word	l4652,ext0
	beq	$1,$2,l4651
	nop
	beq	$1,$2,l4653
	la	$4,ext9+4659
	.word	l4657,ext5
	beq	$1,$2,l4656
	.word	l4659,ext0
	nop
	beq	$1,$2,l4659
	.word	l4662,ext3
l4666:	addiu	$4,$5,1666
	nop
	beq	$1,$2,l4663
	beq	$1,$2,l4664
	nop
l4671:	addiu	$4,$5,1671
	la	$4,ext22+4672
	nop
	beq	$1,$2,l4669
l4675:	addiu	$4,$5,1675
	beq	$1,$2,l4671
	lw	$3,77($sp)
l4678:	addiu	$4,$5,1678
	nop
	nop
	.word	l4678,ext5
	la	$4,ext32+4682
	beq	$1,$2,l4678
l4684:	addiu	$4,$5,1684
	beq	$1,$2,l4680
	beq	$1,$2,l4681
	beq	$1,$2,l4682
	la	$4,ext38+4688
l4689:	addiu	$4,$5,1689
	nop
	.word	l4688,ext1
	.word	l4689,ext2
l4693:	addiu	$4,$5,1693
l4694:	addiu	$4,$5,1694
l4695:	addiu	$4,$5,1695
	la	$4,ext46+4696
	nop
	beq	$1,$2,l4693
	nop
l4700:	addiu	$4,$5,1700
	lw	$3,1($sp)
	beq	$1,$2,l4697
	beq	$1,$2,l4698
	lw	$3,4($sp)
	nop
	nop
	beq	$1,$2,l4702
	la	$4,ext8+4708
	beq	$1,$2,l4704
l4710:	addiu	$4,$5,1710
	la	$4,ext11+4711
	.word	l4709,ext1
	nop
l4714:	addiu	$4,$5,1714
	la	$4,ext15+4715
	.word	l4713,ext5
l4717:	addiu	$4,$5,1717
l4718:	addiu	$4,$5,1718
	beq	$1,$2,l4714
	lw	$3,20($sp)
	nop
l4722:	addiu	$4,$5,1722
	lw	$3,23($sp)
	nop
	nop
	nop
	beq	$1,$2,l4722
	.word	l4725,ext3
	beq	$1,$2,l4724
	la	$4,ext30+4730
	beq	$1,$2,l4726
	nop
	.word	l4730,ext1
	la	$4,ext34+4734
l4735:	addiu	$4,$5,1735
	beq	$1,$2,l4731
	nop
l4738:	addiu	$4,$5,1738
	nop
	beq	$1,$2,l4735
l4741:	addiu	$4,$5,1741
	beq	$1,$2,l4737
	.word	l4740,ext4
l4744:	addiu	$4,$5,1744
	beq	$1,$2,l4740
	lw	$3,46($sp)
	beq	$1,$2,l4742
l4748:	addiu	$4,$5,1748
	lw	$3,49($sp)
	la	$4,ext0+4750
l4751:	addiu	$4,$5,1751
	nop
	nop
	la	$4,ext4+4754
	nop
	lw	$3,56($sp)
l4757:	addiu	$4,$5,1757
	nop
	lw	$3,59($sp)
l4760:	addiu	$4,$5,1760
l4761:	addiu	$4,$5,1761
	.word	l4759,ext2
	beq	$1,$2,l4758
l4764:	addiu	$4,$5,1764
	lw	$3,65($sp)
	la	$4,ext16+4766
	nop
	lw	$3,68($sp)
	beq	$1,$2,l4764
	beq	$1,$2,l4765
	nop
	nop
l4773:	addiu	$4,$5,1773
	nop
	.word	l4772,ext1
l4776:	addiu	$4,$5,1776
	.word	l4774,ext3
	lw	$3,78($sp)
	lw	$3,79($sp)
	nop
	beq	$1,$2,l4776
	nop
	la	$4,ext33+4783
	beq	$1,$2,l4779
	nop
l4786:	addiu	$4,$5,1786
	la	$4,ext37+4787
	nop
l4789:	addiu	$4,$5,1789
	nop
	la	$4,ext41+4791
	la	$4,ext42+4792
	beq	$1,$2,l4788
	.word	l4791,ext6
l4795:	addiu	$4,$5,1795
	beq	$1,$2,l4791
	beq	$1,$2,l4792
	la	$4,ext48+4798
l4799:	addiu	$4,$5,1799
	la	$4,ext0+4800
l4801:	addiu	$4,$5,1801
	lw	$3,2($sp)
	la	$4,ext3+4803
l4804:	addiu	$4,$5,1804
	beq	$1,$2,l4800
	beq	$1,$2,l4801
	nop
	nop
	la	$4,ext9+4809
	.word	l4807,ext1
	beq	$1,$2,l4806
	nop
	nop
	nop
	lw	$3,15($sp)
l4816:	addiu	$4,$5,1816
l4817:	addiu	$4,$5,1817
l4818:	addiu	$4,$5,1818
	lw	$3,19($sp)
	beq	$1,$2,l4815
	beq	$1,$2,l4816
	.word	l4819,ext6
l4823:	addiu	$4,$5,1823
l4824:	addiu	$4,$5,1824
l4825:	addiu	$4,$5,1825
	lw	$3,26($sp)
l4827:	addiu	$4,$5,1827
	nop
	la	$4,ext29+4829
	la	$4,ext30+4830
	la	$4,ext31+4831
l4832:	addiu	$4,$5,1832
	lw	$3,33($sp)
	la	$4,ext34+4834
	.word	l4832,ext5
	beq	$1,$2,l4831
	nop
	beq	$1,$2,l4833
	.word	l4836,ext2
l4840:	addiu	$4,$5,1840
	la	$4,ext41+4841
	nop
l4843:	addiu	$4,$5,1843
l4844:	addiu	$4,$5,1844
l4845:	addiu	$4,$5,1845
	beq	$1,$2,l4841
	nop
l4848:	addiu	$4,$5,1848
	lw	$3,49($sp)
	nop
l4851:	addiu	$4,$5,1851
	nop
	la	$4,ext3+4853
	beq	$1,$2,l4849
	beq	$1,$2,l4850
l4856:	addiu	$4,$5,1856
	nop
	nop
l4859:	addiu	$4,$5,1859
l4860:	addiu	$4,$5,1860
l4861:	addiu	$4,$5,1861
	beq	$1,$2,l4857
	beq	$1,$2,l4858
	nop
	.word	l4862,ext0
l4866:	addiu	$4,$5,1866
	nop
	nop
	nop
	beq	$1,$2,l4865
	lw	$3,71($sp)
	nop
l4873:	addiu	$4,$5,1873
	nop
l4875:	addiu	$4,$5,1875
	beq	$1,$2,l4871
l4877:	addiu	$4,$5,1877
	.word	l4875,ext6
	.word	l4876,ext0
l4880:	addiu	$4,$5,1880
l4881:	addiu	$4,$5,1881
	nop
	nop
l4884:	addiu	$4,$5,1884
	nop
	.word	l4883,ext0
	beq	$1,$2,l4882
	nop
	.word	l4886,ext3
l4890:	addiu	$4,$5,1890
	nop
	beq	$1,$2,l4887
	.word	l4890,ext0
	beq	$1,$2,l4889
	beq	$1,$2,l4890
l4896:	addiu	$4,$5,1896
	la	$4,ext47+4897
	la	$4,ext48+4898
	beq	$1,$2,l4894
l4900:	addiu	$4,$5,1900
	la	$4,ext1+4901
	beq	$1,$2,l4897
	la	$4,ext3+4903
	.word	l4901,ext4
	nop
	la	$4,ext6+4906
	lw	$3,7($sp)
l4908:	addiu	$4,$5,1908
l4909:	addiu	$4,$5,1909
	beq	$1,$2,l4905
	la	$4,ext11+4911
l4912:	addiu	$4,$5,1912
	la	$4,ext13+4913
	.word	l4911,ext0
	.word	l4912,ext1
	nop
	lw	$3,17($sp)
	.word	l4915,ext4
	lw	$3,19($sp)
l4920:	addiu	$4,$5,1920
	lw	$3,21($sp)
	lw	$3,22($sp)
l4923:	addiu	$4,$5,1923
	.word	l4921,ext3
	beq	$1,$2,l4920
	nop
	nop
	beq	$1,$2,l4923
	.word	l4926,ext1
l4930:	addiu	$4,$5,1930
l4931:	addiu	$4,$5,1931
	nop
l4933:	addiu	$4,$5,1933
	lw	$3,34($sp)
	.word	l4932,ext0
	beq	$1,$2,l4931
l4937:	addiu	$4,$5,1937
l4938:	addiu	$4,$5,1938
	beq	$1,$2,l4934
	beq	$1,$2,l4935
	beq	$1,$2,l4936
l4942:	addiu	$4,$5,1942
l4943:	addiu	$4,$5,1943
l4944:	addiu	$4,$5,1944
l4945:	addiu	$4,$5,1945
	beq	$1,$2,l4941
	nop
	nop
	la	$4,ext49+4949
	lw	$3,50($sp)
	lw	$3,51($sp)
	la	$4,ext2+4952
	beq	$1,$2,l4948
	lw	$3,54($sp)
	beq	$1,$2,l4950
	beq	$1,$2,l4951
l4957:	addiu	$4,$5,1957
	beq	$1,$2,l4953
	.word	l4956,ext3
l4960:	addiu	$4,$5,1960
	.word	l4958,ext5
	.word	l4959,ext6
	lw	$3,63($sp)
	lw	$3,64($sp)
l4965:	addiu	$4,$5,1965
	beq	$1,$2,l4961
l4967:	addiu	$4,$5,1967
	la	$4,ext18+4968
	beq	$1,$2,l4964
	beq	$1,$2,l4965
	nop
	beq	$1,$2,l4967
	nop
	beq	$1,$2,l4969
l4975:	addiu	$4,$5,1975
	beq	$1,$2,l4971
	beq	$1,$2,l4972
	la	$4,ext28+4978
l4979:	addiu	$4,$5,1979
	lw	$3,80($sp)
	nop
l4982:	addiu	$4,$5,1982
	nop
	beq	$1,$2,l4979
l4985:	addiu	$4,$5,1985
	.word	l4983,ext2
	nop
	.word	l4985,ext4
	nop
	nop
	nop
	beq	$1,$2,l4987
	beq	$1,$2,l4988
l4994:	addiu	$4,$5,1994
	.word	l4992,ext4
	nop
	nop
	nop
	beq	$1,$2,l4994
	.word	l4997,ext2
	beq	$1,$2,l4996
	nop
l5003:	addiu	$4,$5,2003
l5004:	addiu	$4,$5,2004
l5005:	addiu	$4,$5,2005
l5006:	addiu	$4,$5,2006
l5007:	addiu	$4,$5,2007
	beq	$1,$2,l5003
	.word	l5006,ext4
	la	$4,ext10+5010
	nop
l5012:	addiu	$4,$5,2012
l5013:	addiu	$4,$5,2013
	beq	$1,$2,l5009
	lw	$3,15($sp)
l5016:	addiu	$4,$5,2016
l5017:	addiu	$4,$5,2017
l5018:	addiu	$4,$5,2018
	nop
l5020:	addiu	$4,$5,2020
l5021:	addiu	$4,$5,2021
l5022:	addiu	$4,$5,2022
	la	$4,ext23+5023
	.word	l5021,ext5
	lw	$3,25($sp)
	nop
	beq	$1,$2,l5022
l5028:	addiu	$4,$5,2028
l5029:	addiu	$4,$5,2029
l5030:	addiu	$4,$5,2030
	lw	$3,31($sp)
	beq	$1,$2,l5027
	beq	$1,$2,l5028
	beq	$1,$2,l5029
l5035:	addiu	$4,$5,2035
	beq	$1,$2,l5031
l5037:	addiu	$4,$5,2037
l5038:	addiu	$4,$5,2038
	nop
l5040:	addiu	$4,$5,2040
	lw	$3,41($sp)
	beq	$1,$2,l5037
	beq	$1,$2,l5038
	nop
	la	$4,ext45+5045
	nop
l5047:	addiu	$4,$5,2047
	la	$4,ext48+5048
l5049:	addiu	$4,$5,2049
	nop
l5051:	addiu	$4,$5,2051
l5052:	addiu	$4,$5,2052
	nop
	la	$4,ext4+5054
	beq	$1,$2,l5050
	beq	$1,$2,l5051
	nop
	nop
	beq	$1,$2,l5054
	beq	$1,$2,l5055
l5061:	addiu	$4,$5,2061
	beq	$1,$2,l5057
l5063:	addiu	$4,$5,2063
	la	$4,ext14+5064
	beq	$1,$2,l5060
	nop
	lw	$3,67($sp)
	nop
	lw	$3,69($sp)
l5070:	addiu	$4,$5,2070
	beq	$1,$2,l5066
	beq	$1,$2,l5067
	beq	$1,$2,l5068
l5074:	addiu	$4,$5,2074
	nop
	nop
	nop
l5078:	addiu	$4,$5,2078
l5079:	addiu	$4,$5,2079
	beq	$1,$2,l5075
	nop
	lw	$3,82($sp)
	lw	$3,83($sp)
l5084:	addiu	$4,$5,2084
l5085:	addiu	$4,$5,2085
	nop
	beq	$1,$2,l5082
	beq	$1,$2,l5083
	beq	$1,$2,l5084
	beq	$1,$2,l5085
	beq	$1,$2,l5086
l5092:	addiu	$4,$5,2092
l5093:	addiu	$4,$5,2093
l5094:	addiu	$4,$5,2094
l5095:	addiu	$4,$5,2095
	beq	$1,$2,l5091
	lw	$3,97($sp)
	nop
	.word	l5096,ext3
	.word	l5097,ext4
	beq	$1,$2,l5096
	lw	$3,2($sp)
l5103:	addiu	$4,$5,2103
	beq	$1,$2,l5099
	beq	$1,$2,l5100
	la	$4,ext6+5106
	nop
l5108:	addiu	$4,$5,2108
l5109:	addiu	$4,$5,2109
	beq	$1,$2,l5105
	.word	l5108,ext1
	nop
l5113:	addiu	$4,$5,2113
l5114:	addiu	$4,$5,2114
	nop
l5116:	addiu	$4,$5,2116
	beq	$1,$2,l5112
l5118:	addiu	$4,$5,2118
l5119:	addiu	$4,$5,2119
	lw	$3,20($sp)
	la	$4,ext21+5121
	beq	$1,$2,l5117
	beq	$1,$2,l5118
	nop
	nop
l5126:	addiu	$4,$5,2126
	nop
l5128:	addiu	$4,$5,2128
l5129:	addiu	$4,$5,2129
	beq	$1,$2,l5125
	lw	$3,31($sp)
	la	$4,ext32+5132
l5133:	addiu	$4,$5,2133
	nop
	.word	l5132,ext4
	lw	$3,36($sp)
	nop
	nop
	la	$4,ext39+5139
	beq	$1,$2,l5135
	lw	$3,41($sp)
	.word	l5139,ext4
l5143:	addiu	$4,$5,2143
	lw	$3,44($sp)
	beq	$1,$2,l5140
	la	$4,ext46+5146
l5147:	addiu	$4,$5,2147
l5148:	addiu	$4,$5,2148
	la	$4,ext49+5149
	beq	$1,$2,l5145
	nop
	nop
	la	$4,ext3+5153
	nop
l5155:	addiu	$4,$5,2155
	beq	$1,$2,l5151
	beq	$1,$2,l5152
	beq	$1,$2,l5153
l5159:	addiu	$4,$5,2159
	beq	$1,$2,l5155
	beq	$1,$2,l5156
	nop
	beq	$1,$2,l5158
l5164:	addiu	$4,$5,2164
	nop
	.word	l5163,ext0
l5167:	addiu	$4,$5,2167
l5168:	addiu	$4,$5,2168
l5169:	addiu	$4,$5,2169
	.word	l5167,ext4
l5171:	addiu	$4,$5,2171
	nop
	.word	l5170,ext0
	nop
	nop
	lw	$3,76($sp)
	la	$4,ext27+5177
	nop
l5179:	addiu	$4,$5,2179
	la	$4,ext30+5180
	la	$4,ext31+5181
l5182:	addiu	$4,$5,2182
	la	$4,ext33+5183
l5184:	addiu	$4,$5,2184
	lw	$3,85($sp)
l5186:	addiu	$4,$5,2186
	.word	l5184,ext0
	lw	$3,88($sp)
	nop
	lw	$3,90($sp)
	.word	l5188,ext4
	lw	$3,92($sp)
	.word	l5190,ext6
	lw	$3,94($sp)
	nop
	nop
	.word	l5194,ext3
l5198:	addiu	$4,$5,2198
l5199:	addiu	$4,$5,2199
	.word	l5197,ext6
	nop
l5202:	addiu	$4,$5,2202
	nop
l5204:	addiu	$4,$5,2204
	beq	$1,$2,l5200
l5206:	addiu	$4,$5,2206
	nop
l5208:	addiu	$4,$5,2208
	beq	$1,$2,l5204
	nop
	lw	$3,11($sp)
	nop
	la	$4,ext13+5213
l5214:	addiu	$4,$5,2214
	beq	$1,$2,l5210
	lw	$3,16($sp)
	beq	$1,$2,l5212
	nop
	la	$4,ext19+5219
	beq	$1,$2,l5215
	lw	$3,21($sp)
	beq	$1,$2,l5217
	beq	$1,$2,l5218
l5224:	addiu	$4,$5,2224
	beq	$1,$2,l5220
	nop
	beq	$1,$2,l5222
	nop
	beq	$1,$2,l5224
	beq	$1,$2,l5225
	nop
	lw	$3,32($sp)
	beq	$1,$2,l5228
l5234:	addiu	$4,$5,2234
	nop
	beq	$1,$2,l5231
	.word	l5234,ext1
	nop
	beq	$1,$2,l5234
	beq	$1,$2,l5235
l5241:	addiu	$4,$5,2241
	.word	l5239,ext6
l5243:	addiu	$4,$5,2243
	lw	$3,44($sp)
l5245:	addiu	$4,$5,2245
l5246:	addiu	$4,$5,2246
	.word	l5244,ext4
l5248:	addiu	$4,$5,2248
l5249:	addiu	$4,$5,2249
l5250:	addiu	$4,$5,2250
l5251:	addiu	$4,$5,2251
	nop
l5253:	addiu	$4,$5,2253
l5254:	addiu	$4,$5,2254
l5255:	addiu	$4,$5,2255
	beq	$1,$2,l5251
	beq	$1,$2,l5252
	la	$4,ext8+5258
	beq	$1,$2,l5254
	la	$4,ext10+5260
	.word	l5258,ext4
	lw	$3,62($sp)
l5263:	addiu	$4,$5,2263
l5264:	addiu	$4,$5,2264
	lw	$3,65($sp)
	la	$4,ext16+5266
l5267:	addiu	$4,$5,2267
	nop
	lw	$3,69($sp)
	la	$4,ext20+5270
	la	$4,ext21+5271
	nop
	.word	l5270,ext2
	.word	l5271,ext3
	lw	$3,75($sp)
	la	$4,ext26+5276
	beq	$1,$2,l5272
	la	$4,ext28+5278
	nop
	la	$4,ext30+5280
l5281:	addiu	$4,$5,2281
	beq	$1,$2,l5277
	.word	l5280,ext5
l5284:	addiu	$4,$5,2284
l5285:	addiu	$4,$5,2285
l5286:	addiu	$4,$5,2286
	.word	l5284,ext2
	.word	l5285,ext3
	nop
	lw	$3,90($sp)
	nop
l5292:	addiu	$4,$5,2292
	lw	$3,93($sp)
	beq	$1,$2,l5289
	lw	$3,95($sp)
	nop
l5297:	addiu	$4,$5,2297
	nop
	lw	$3,99($sp)
l5300:	addiu	$4,$5,2300
	beq	$1,$2,l5296
	lw	$3,2($sp)
	nop
	nop
	lw	$3,5($sp)
	.word	l5303,ext0
l5307:	addiu	$4,$5,2307
	nop
l5309:	addiu	$4,$5,2309
	lw	$3,10($sp)
l5311:	addiu	$4,$5,2311
	nop
l5313:	addiu	$4,$5,2313
	nop
	lw	$3,15($sp)
	la	$4,ext16+5316
	beq	$1,$2,l5312
	lw	$3,18($sp)
	la	$4,ext19+5319
	lw	$3,20($sp)
	beq	$1,$2,l5316
l5322:	addiu	$4,$5,2322
	la	$4,ext23+5323
	.word	l5321,ext4
l5325:	addiu	$4,$5,2325
	.word	l5323,ext6
	lw	$3,27($sp)
l5328:	addiu	$4,$5,2328
l5329:	addiu	$4,$5,2329
	la	$4,ext30+5330
	nop
l5332:	addiu	$4,$5,2332
	nop
	lw	$3,34($sp)
	la	$4,ext35+5335
	beq	$1,$2,l5331
	la	$4,ext37+5337
	nop
l5339:	addiu	$4,$5,2339
	beq	$1,$2,l5335
l5341:	addiu	$4,$5,2341
l5342:	addiu	$4,$5,2342
l5343:	addiu	$4,$5,2343
	la	$4,ext44+5344
	la	$4,ext45+5345
l5346:	addiu	$4,$5,2346
	lw	$3,47($sp)
	nop
	beq	$1,$2,l5344
	beq	$1,$2,l5345
	nop
	nop
	beq	$1,$2,l5348
l5354:	addiu	$4,$5,2354
	nop
	la	$4,ext6+5356
l5357:	addiu	$4,$5,2357
	nop
l5359:	addiu	$4,$5,2359
l5360:	addiu	$4,$5,2360
	nop
	lw	$3,62($sp)
	la	$4,ext13+5363
	la	$4,ext14+5364
	la	$4,ext15+5365
	la	$4,ext16+5366
	beq	$1,$2,l5362
	.word	l5365,ext6
	beq	$1,$2,l5364
	.word	l5367,ext1
	la	$4,ext21+5371
	la	$4,ext22+5372
	beq	$1,$2,l5368
l5374:	addiu	$4,$5,2374
	nop
	nop
	nop
l5378:	addiu	$4,$5,2378
	nop
	.word	l5377,ext4
	beq	$1,$2,l5376
	nop
	nop
	.word	l5381,ext1
	.word	l5382,ext2
	lw	$3,86($sp)
	nop
	la	$4,ext38+5388
	beq	$1,$2,l5384
l5390:	addiu	$4,$5,2390
	la	$4,ext41+5391
l5392:	addiu	$4,$5,2392
	lw	$3,93($sp)
l5394:	addiu	$4,$5,2394
	lw	$3,95($sp)
	.word	l5393,ext6
	beq	$1,$2,l5392
	nop
	beq	$1,$2,l5394
l5400:	addiu	$4,$5,2400
	nop
	beq	$1,$2,l5397
	beq	$1,$2,l5398
l5404:	addiu	$4,$5,2404
	la	$4,ext5+5405
	nop
	beq	$1,$2,l5402
	beq	$1,$2,l5403
	la	$4,ext9+5409
	.word	l5407,ext6
	lw	$3,11($sp)
	.word	l5409,ext1
l5413:	addiu	$4,$5,2413
	nop
	nop
l5416:	addiu	$4,$5,2416
	lw	$3,17($sp)
l5418:	addiu	$4,$5,2418
	beq	$1,$2,l5414
	beq	$1,$2,l5415
	nop
	beq	$1,$2,l5417
	nop
	lw	$3,24($sp)
	nop
	.word	l5423,ext1
	lw	$3,27($sp)
l5428:	addiu	$4,$5,2428
l5429:	addiu	$4,$5,2429
	beq	$1,$2,l5425
	.word	l5428,ext6
	.word	l5429,ext0
l5433:	addiu	$4,$5,2433
l5434:	addiu	$4,$5,2434
	lw	$3,35($sp)
	.word	l5433,ext4
	lw	$3,37($sp)
l5438:	addiu	$4,$5,2438
	lw	$3,39($sp)
	la	$4,ext40+5440
	la	$4,ext41+5441
l5442:	addiu	$4,$5,2442
	beq	$1,$2,l5438
	beq	$1,$2,l5439
	la	$4,ext45+5445
l5446:	addiu	$4,$5,2446
	nop
	beq	$1,$2,l5443
	.word	l5446,ext3
	beq	$1,$2,l5445
l5451:	addiu	$4,$5,2451
l5452:	addiu	$4,$5,2452
	beq	$1,$2,l5448
l5454:	addiu	$4,$5,2454
	.word	l5452,ext2
	nop
l5457:	addiu	$4,$5,2457
	la	$4,ext8+5458
	beq	$1,$2,l5454
l5460:	addiu	$4,$5,2460
	lw	$3,61($sp)
	lw	$3,62($sp)
	beq	$1,$2,l5458
	beq	$1,$2,l5459
	la	$4,ext15+5465
	beq	$1,$2,l5461
	beq	$1,$2,l5462
l5468:	addiu	$4,$5,2468
	.word	l5466,ext2
	.word	l5467,ext3
	la	$4,ext21+5471
l5472:	addiu	$4,$5,2472
l5473:	addiu	$4,$5,2473
	beq	$1,$2,l5469
l5475:	addiu	$4,$5,2475
l5476:	addiu	$4,$5,2476
	nop
l5478:	addiu	$4,$5,2478
	beq	$1,$2,l5474
	beq	$1,$2,l5475
	lw	$3,81($sp)
	nop
	.word	l5480,ext2
	lw	$3,84($sp)
	lw	$3,85($sp)
	beq	$1,$2,l5481
l5487:	addiu	$4,$5,2487
	lw	$3,88($sp)
	beq	$1,$2,l5484
l5490:	addiu	$4,$5,2490
	lw	$3,91($sp)
	la	$4,ext42+5492
l5493:	addiu	$4,$5,2493
	beq	$1,$2,l5489
l5495:	addiu	$4,$5,2495
	.word	l5493,ext1
	nop
	nop
	beq	$1,$2,l5494
	beq	$1,$2,l5495
	beq	$1,$2,l5496
l5502:	addiu	$4,$5,2502
l5503:	addiu	$4,$5,2503
	.word	l5501,ext2
	beq	$1,$2,l5500
	beq	$1,$2,l5501
	.word	l5504,ext5
l5508:	addiu	$4,$5,2508
l5509:	addiu	$4,$5,2509
	beq	$1,$2,l5505
l5511:	addiu	$4,$5,2511
	nop
	nop
	la	$4,ext14+5514
	beq	$1,$2,l5510
l5516:	addiu	$4,$5,2516
	nop
l5518:	addiu	$4,$5,2518
	lw	$3,19($sp)
	la	$4,ext20+5520
l5521:	addiu	$4,$5,2521
	la	$4,ext22+5522
l5523:	addiu	$4,$5,2523
	beq	$1,$2,l5519
	nop
	.word	l5523,ext3
	.word	l5524,ext4
	.word	l5525,ext5
	beq	$1,$2,l5524
	.word	l5527,ext0
	beq	$1,$2,l5526
	nop
	.word	l5530,ext3
	beq	$1,$2,l5529
l5535:	addiu	$4,$5,2535
	nop
	beq	$1,$2,l5532
	beq	$1,$2,l5533
l5539:	addiu	$4,$5,2539
	nop
	nop
l5542:	addiu	$4,$5,2542
l5543:	addiu	$4,$5,2543
	beq	$1,$2,l5539
	la	$4,ext45+5545
	nop
	beq	$1,$2,l5542
	beq	$1,$2,l5543
	la	$4,ext49+5549
l5550:	addiu	$4,$5,2550
	la	$4,ext1+5551
	la	$4,ext2+5552
	nop
	beq	$1,$2,l5549
	beq	$1,$2,l5550
	nop
l5557:	addiu	$4,$5,2557
	nop
	la	$4,ext9+5559
	la	$4,ext10+5560
	beq	$1,$2,l5556
	.word	l5559,ext4
	nop
	nop
	lw	$3,65($sp)
l5566:	addiu	$4,$5,2566
	beq	$1,$2,l5562
l5568:	addiu	$4,$5,2568
	la	$4,ext19+5569
	.word	l5567,ext5
l5571:	addiu	$4,$5,2571
	nop
	beq	$1,$2,l5568
	.word	l5571,ext2
	la	$4,ext25+5575
	nop
	nop
	lw	$3,78($sp)
l5579:	addiu	$4,$5,2579
l5580:	addiu	$4,$5,2580
	nop
	beq	$1,$2,l5577
	lw	$3,83($sp)
	lw	$3,84($sp)
l5585:	addiu	$4,$5,2585
	.word	l5583,ext0
l5587:	addiu	$4,$5,2587
	nop
l5589:	addiu	$4,$5,2589
	beq	$1,$2,l5585
	nop
	lw	$3,92($sp)
	beq	$1,$2,l5588
l5594:	addiu	$4,$5,2594
	beq	$1,$2,l5590
	nop
	.word	l5594,ext4
l5598:	addiu	$4,$5,2598
	la	$4,ext49+5599
	nop
	lw	$3,1($sp)
	beq	$1,$2,l5597
	.word	l5600,ext3
	beq	$1,$2,l5599
l5605:	addiu	$4,$5,2605
	lw	$3,6($sp)
	la	$4,ext7+5607
	.word	l5605,ext1
	nop
	.word	l5607,ext3
	beq	$1,$2,l5606
l5612:	addiu	$4,$5,2612
	nop
	beq	$1,$2,l5609
	nop
	beq	$1,$2,l5611
	.word	l5614,ext3
	beq	$1,$2,l5613
	lw	$3,19($sp)
	lw	$3,20($sp)
	lw	$3,21($sp)
l5622:	addiu	$4,$5,2622
	la	$4,ext23+5623
	nop
	la	$4,ext25+5625
	beq	$1,$2,l5621
l5627:	addiu	$4,$5,2627
l5628:	addiu	$4,$5,2628
l5629:	addiu	$4,$5,2629
l5630:	addiu	$4,$5,2630
l5631:	addiu	$4,$5,2631
	beq	$1,$2,l5627
	la	$4,ext33+5633
	beq	$1,$2,l5629
	beq	$1,$2,l5630
	lw	$3,36($sp)
	la	$4,ext37+5637
l5638:	addiu	$4,$5,2638
	beq	$1,$2,l5634
l5640:	addiu	$4,$5,2640
	lw	$3,41($sp)
	nop
	lw	$3,43($sp)
l5644:	addiu	$4,$5,2644
	nop
l5646:	addiu	$4,$5,2646
l5647:	addiu	$4,$5,2647
l5648:	addiu	$4,$5,2648
	nop
	nop
l5651:	addiu	$4,$5,2651
	lw	$3,52($sp)
l5653:	addiu	$4,$5,2653
	lw	$3,54($sp)
l5655:	addiu	$4,$5,2655
	nop
	beq	$1,$2,l5652
l5658:	addiu	$4,$5,2658
	beq	$1,$2,l5654
l5660:	addiu	$4,$5,2660
	beq	$1,$2,l5656
	lw	$3,62($sp)
l5663:	addiu	$4,$5,2663
	nop
	lw	$3,65($sp)
	beq	$1,$2,l5661
	beq	$1,$2,l5662
	.word	l5665,ext5
l5669:	addiu	$4,$5,2669
	la	$4,ext20+5670
	beq	$1,$2,l5666
	nop
l5673:	addiu	$4,$5,2673
l5674:	addiu	$4,$5,2674
	lw	$3,75($sp)
l5676:	addiu	$4,$5,2676
l5677:	addiu	$4,$5,2677
l5678:	addiu	$4,$5,2678
	nop
	beq	$1,$2,l5675
	la	$4,ext31+5681
	la	$4,ext32+5682
l5683:	addiu	$4,$5,2683
l5684:	addiu	$4,$5,2684
l5685:	addiu	$4,$5,2685
	beq	$1,$2,l5681
	nop
	nop
	la	$4,ext39+5689
l5690:	addiu	$4,$5,2690
l5691:	addiu	$4,$5,2691
l5692:	addiu	$4,$5,2692
	.word	l5690,ext2
	lw	$3,94($sp)
	beq	$1,$2,l5690
	la	$4,ext46+5696
l5697:	addiu	$4,$5,2697
	.word	l5695,ext0
	nop
	.word	l5697,ext2
	la	$4,ext1+5701
l5702:	addiu	$4,$5,2702
l5703:	addiu	$4,$5,2703
	la	$4,ext4+5704
	beq	$1,$2,l5700
	la	$4,ext6+5706
	.word	l5704,ext2
	beq	$1,$2,l5703
	la	$4,ext9+5709
	la	$4,ext10+5710
	nop
	.word	l5709,ext0
	la	$4,ext13+5713
l5714:	addiu	$4,$5,2714
	beq	$1,$2,l5710
l5716:	addiu	$4,$5,2716
l5717:	addiu	$4,$5,2717
	beq	$1,$2,l5713
	lw	$3,19($sp)
	nop
	beq	$1,$2,l5716
	la	$4,ext22+5722
	.word	l5720,ext4
	beq	$1,$2,l5719
	lw	$3,25($sp)
l5726:	addiu	$4,$5,2726
	.word	l5724,ext1
	lw	$3,28($sp)
	lw	$3,29($sp)
	lw	$3,30($sp)
	nop
l5732:	addiu	$4,$5,2732
	nop
	lw	$3,34($sp)
	beq	$1,$2,l5730
	nop
	la	$4,ext37+5737
l5738:	addiu	$4,$5,2738
	la	$4,ext39+5739
	.word	l5737,ext0
	la	$4,ext41+5741
	beq	$1,$2,l5737
	beq	$1,$2,l5738
	beq	$1,$2,l5739
l5745:	addiu	$4,$5,2745
l5746:	addiu	$4,$5,2746
	beq	$1,$2,l5742
	.word	l5745,ext1
	beq	$1,$2,l5744
	beq	$1,$2,l5745
l5751:	addiu	$4,$5,2751
	nop
l5753:	addiu	$4,$5,2753
	beq	$1,$2,l5749
	nop
l5756:	addiu	$4,$5,2756
	nop
	.word	l5755,ext4
l5759:	addiu	$4,$5,2759
	.word	l5757,ext6
l5761:	addiu	$4,$5,2761
	nop
	la	$4,ext13+5763
	lw	$3,64($sp)
	nop
	beq	$1,$2,l5761
l5767:	addiu	$4,$5,2767
	lw	$3,68($sp)
	beq	$1,$2,l5764
	beq	$1,$2,l5765
	nop
l5772:	addiu	$4,$5,2772
l5773:	addiu	$4,$5,2773
	la	$4,ext24+5774
	lw	$3,75($sp)
	beq	$1,$2,l5771
l5777:	addiu	$4,$5,2777
	beq	$1,$2,l5773
	nop
	.word	l5777,ext5
l5781:	addiu	$4,$5,2781
	lw	$3,82($sp)
	la	$4,ext33+5783
	nop
	beq	$1,$2,l5780
	la	$4,ext36+5786
	la	$4,ext37+5787
	nop
	la	$4,ext39+5789
l5790:	addiu	$4,$5,2790
	beq	$1,$2,l5786
	lw	$3,92($sp)
l5793:	addiu	$4,$5,2793
l5794:	addiu	$4,$5,2794
	nop
	.word	l5793,ext0
l5797:	addiu	$4,$5,2797
	beq	$1,$2,l5793
l5799:	addiu	$4,$5,2799
	nop
l5801:	addiu	$4,$5,2801
l5802:	addiu	$4,$5,2802
	nop
	lw	$3,4($sp)
l5805:	addiu	$4,$5,2805
l5806:	addiu	$4,$5,2806
l5807:	addiu	$4,$5,2807
	la	$4,ext8+5808
	lw	$3,9($sp)
	la	$4,ext10+5810
l5811:	addiu	$4,$5,2811
	lw	$3,12($sp)
l5813:	addiu	$4,$5,2813
	lw	$3,14($sp)
	.word	l5812,ext5
	.word	l5813,ext6
	lw	$3,17($sp)
l5818:	addiu	$4,$5,2818
	lw	$3,19($sp)
l5820:	addiu	$4,$5,2820
	nop
	nop
l5823:	addiu	$4,$5,2823
	la	$4,ext24+5824
	nop
l5826:	addiu	$4,$5,2826
l5827:	addiu	$4,$5,2827
	lw	$3,28($sp)
	.word	l5826,ext5
	nop
	beq	$1,$2,l5826
	la	$4,ext32+5832
	beq	$1,$2,l5828
	beq	$1,$2,l5829
l5835:	addiu	$4,$5,2835
	nop
	lw	$3,37($sp)
l5838:	addiu	$4,$5,2838
	beq	$1,$2,l5834
	beq	$1,$2,l5835
l5841:	addiu	$4,$5,2841
	beq	$1,$2,l5837
l5843:	addiu	$4,$5,2843
l5844:	addiu	$4,$5,2844
	nop
	nop
	nop
	.word	l5845,ext3
l5849:	addiu	$4,$5,2849
	beq	$1,$2,l5845
	.word	l5848,ext6
	lw	$3,52($sp)
	nop
	.word	l5851,ext2
	la	$4,ext5+5855
	lw	$3,56($sp)
	nop
	beq	$1,$2,l5853
l5859:	addiu	$4,$5,2859
	la	$4,ext10+5860
	nop
	lw	$3,62($sp)
l5863:	addiu	$4,$5,2863
	lw	$3,64($sp)
	nop
	lw	$3,66($sp)
	.word	l5864,ext1
l5868:	addiu	$4,$5,2868
	.word	l5866,ext3
	nop
	nop
	.word	l5869,ext6
l5873:	addiu	$4,$5,2873
	lw	$3,74($sp)
l5875:	addiu	$4,$5,2875
	nop
l5877:	addiu	$4,$5,2877
	beq	$1,$2,l5873
	nop
l5880:	addiu	$4,$5,2880
l5881:	addiu	$4,$5,2881
l5882:	addiu	$4,$5,2882
	nop
	lw	$3,84($sp)
l5885:	addiu	$4,$5,2885
	lw	$3,86($sp)
	lw	$3,87($sp)
	lw	$3,88($sp)
	nop
	lw	$3,90($sp)
	beq	$1,$2,l5886
	lw	$3,92($sp)
	la	$4,ext43+5893
l5894:	addiu	$4,$5,2894
	nop
l5896:	addiu	$4,$5,2896
l5897:	addiu	$4,$5,2897
	beq	$1,$2,l5893
l5899:	addiu	$4,$5,2899
	nop
	la	$4,ext1+5901
	beq	$1,$2,l5897
	beq	$1,$2,l5898
	nop
	beq	$1,$2,l5900
	beq	$1,$2,l5901
	beq	$1,$2,l5902
	.word	l5905,ext0
l5909:	addiu	$4,$5,2909
l5910:	addiu	$4,$5,2910
	.word	l5908,ext3
	beq	$1,$2,l5907
	la	$4,ext13+5913
l5914:	addiu	$4,$5,2914
l5915:	addiu	$4,$5,2915
l5916:	addiu	$4,$5,2916
	nop
	lw	$3,18($sp)
	beq	$1,$2,l5914
l5920:	addiu	$4,$5,2920
l5921:	addiu	$4,$5,2921
	lw	$3,22($sp)
l5923:	addiu	$4,$5,2923
	beq	$1,$2,l5919
	la	$4,ext25+5925
	nop
l5927:	addiu	$4,$5,2927
l5928:	addiu	$4,$5,2928
	lw	$3,29($sp)
l5930:	addiu	$4,$5,2930
	.word	l5928,ext2
	beq	$1,$2,l5927
	nop
	.word	l5931,ext5
	lw	$3,35($sp)
	nop
	beq	$1,$2,l5932
l5938:	addiu	$4,$5,2938
	beq	$1,$2,l5934
	beq	$1,$2,l5935
	la	$4,ext41+5941
l5942:	addiu	$4,$5,2942
	nop
	nop
	lw	$3,45($sp)
	lw	$3,46($sp)
	la	$4,ext47+5947
	beq	$1,$2,l5943
l5949:	addiu	$4,$5,2949
	la	$4,ext0+5950
l5951:	addiu	$4,$5,2951
l5952:	addiu	$4,$5,2952
	nop
	la	$4,ext4+5954
	lw	$3,55($sp)
	lw	$3,56($sp)
	la	$4,ext7+5957
	beq	$1,$2,l5953
	.word	l5956,ext2
	nop
l5961:	addiu	$4,$5,2961
	beq	$1,$2,l5957
	la	$4,ext13+5963
	la	$4,ext14+5964
	beq	$1,$2,l5960
	.word	l5963,ext2
	lw	$3,67($sp)
	nop
	la	$4,ext19+5969
l5970:	addiu	$4,$5,2970
	nop
	.word	l5969,ext1
	nop
	beq	$1,$2,l5969
	nop
l5976:	addiu	$4,$5,2976
l5977:	addiu	$4,$5,2977
l5978:	addiu	$4,$5,2978
	la	$4,ext29+5979
	beq	$1,$2,l5975
	nop
l5982:	addiu	$4,$5,2982
	nop
l5984:	addiu	$4,$5,2984
	beq	$1,$2,l5980
	beq	$1,$2,l5981
	nop
	beq	$1,$2,l5983
l5989:	addiu	$4,$5,2989
	la	$4,ext40+5990
l5991:	addiu	$4,$5,2991
	la	$4,ext42+5992
	nop
l5994:	addiu	$4,$5,2994
	beq	$1,$2,l5990
	la	$4,ext46+5996
l5997:	addiu	$4,$5,2997
	beq	$1,$2,l5993
	nop
	.data
	.word	0,start+0
	.word	1,start+1
	.word	2,start+2
	.word	3,start+3
	.word	4,start+4
	.word	5,start+5
	.word	6,start+6
	.word	7,start+7
	.word	8,start+8
	.word	9,start+9
	.word	10,start+10
	.word	11,start+11
	.word	12,start+12
	.word	13,start+13
	.word	14,start+14
	.word	15,start+15
	.word	16,start+16
	.word	17,start+17
	.word	18,start+18
	.word	19,start+19
	.word	20,start+20
	.word	21,start+21
	.word	22,start+22
	.word	23,start+23
	.word	24,start+24
	.word	25,start+25
	.word	26,start+26
	.word	27,start+27
	.word	28,start+28
	.word	29,start+29
	.word	30,start+30
	.word	31,start+31
	.word	32,start+32
	.word	33,start+33
	.word	34,start+34
	.word	35,start+35
	.word	36,start+36
	.word	37,start+37
	.word	38,start+38
	.word	39,start+39
	.word	40,start+40
	.word	41,start+41
	.word	42,start+42
	.word	43,start+43
	.word	44,start+44
	.word	45,start+45
	.word	46,start+46
	.word	47,start+47
	.word	48,start+48
	.word	49,start+49
	.word	50,start+50
	.word	51,start+51
	.word	52,start+52
	.word	53,start+53
	.word	54,start+54
	.word	55,start+55
	.word	56,start+56
	.word	57,start+57
	.word	58,start+58
	.word	59,start+59
	.word	60,start+60
	.word	61,start+61
	.word	62,start+62
	.word	63,start+63
	.word	64,start+64
	.word	65,start+65
	.word	66,start+66
	.word	67,start+67
	.word	68,start+68
	.word	69,start+69
	.word	70,start+70
	.word	71,start+71
	.word	72,start+72
	.word	73,start+73
	.word	74,start+74
	.word	75,start+75
	.word	76,start+76
	.word	77,start+77
	.word	78,start+78
	.word	79,start+79
	.word	80,start+80
	.word	81,start+81
	.word	82,start+82
	.word	83,start+83
	.word	84,start+84
	.word	85,start+85
	.word	86,start+86
	.word	87,start+87
	.word	88,start+88
	.word	89,start+89
	.word	90,start+90
	.word	91,start+91
	.word	92,start+92
	.word	93,start+93
	.word	94,start+94
	.word	95,start+95
	.word	96,start+96
	.word	97,start+97
	.word	98,start+98
	.word	99,start+99
	.word	100,start+100
	.word	101,start+101
	.word	102,start+102
	.word	103,start+103
	.word	104,start+104
	.word	105,start+105
	.word	106,start+106
	.word	107,start+107
	.word	108,start+108
	.word	109,start+109
	.word	110,start+110
	.word	111,start+111
	.word	112,start+112
	.word	113,start+113
	.word	114,start+114
	.word	115,start+115
	.word	116,start+116
	.word	117,start+117
	.word	118,start+118
	.word	119,start+119
	.word	120,start+120
	.word	121,start+121
	.word	122,start+122
	.word	123,start+123
	.word	124,start+124
	.word	125,start+125
	.word	126,start+126
	.word	127,start+127
	.word	128,start+128
	.word	129,start+129
	.word	130,start+130
	.word	131,start+131
	.word	132,start+132
	.word	133,start+133
	.word	134,start+134
	.word	135,start+135
	.word	136,start+136
	.word	137,start+137
	.word	138,start+138
	.word	139,start+139
	.word	140,start+140
	.word	141,start+141
	.word	142,start+142
	.word	143,start+143
	.word	144,start+144
	.word	145,start+145
	.word	146,start+146
	.word	147,start+147
	.word	148,start+148
	.word	149,start+149
	.word	150,start+150
	.word	151,start+151
	.word	152,start+152
	.word	153,start+153
	.word	154,start+154
	.word	155,start+155
	.word	156,start+156
	.word	157,start+157
	.word	158,start+158
	.word	159,start+159
	.word	160,start+160
	.word	161,start+161
	.word	162,start+162
	.word	163,start+163
	.word	164,start+164
	.word	165,start+165
	.word	166,start+166
	.word	167,start+167
	.word	168,start+168
	.word	169,start+169
	.word	170,start+170
	.word	171,start+171
	.word	172,start+172
	.word	173,start+173
	.word	174,start+174
	.word	175,start+175
	.word	176,start+176
	.word	177,start+177
	.word	178,start+178
	.word	179,start+179
	.word	180,start+180
	.word	181,start+181
	.word	182,start+182
	.word	183,start+183
	.word	184,start+184
	.word	185,start+185
	.word	186,start+186
	.word	187,start+187
	.word	188,start+188
	.word	189,start+189
	.word	190,start+190
	.word	191,start+191
	.word	192,start+192
	.word	193,start+193
	.word	194,start+194
	.word	195,start+195
	.word	196,start+196
	.word	197,start+197
	.word	198,start+198
	.word	199,start+199
	.word	200,start+200
	.word	201,start+201
	.word	202,start+202
	.word	203,start+203
	.word	204,start+204
	.word	205,start+205
	.word	206,start+206
	.word	207,start+207
	.word	208,start+208
	.word	209,start+209
	.word	210,start+210
	.word	211,start+211
	.word	212,start+212
	.word	213,start+213
	.word	214,start+214
	.word	215,start+215
	.word	216,start+216
	.word	217,start+217
	.word	218,start+218
	.word	219,start+219
	.word	220,start+220
	.word	221,start+221
	.word	222,start+222
	.word	223,start+223
	.word	224,start+224
	.word	225,start+225
	.word	226,start+226
	.word	227,start+227
	.word	228,start+228
	.word	229,start+229
	.word	230,start+230
	.word	231,start+231
	.word	232,start+232
	.word	233,start+233
	.word	234,start+234
	.word	235,start+235
	.word	236,start+236
	.word	237,start+237
	.word	238,start+238
	.word	239,start+239
	.word	240,start+240
	.word	241,start+241
	.word	242,start+242
	.word	243,start+243
	.word	244,start+244
	.word	245,start+245
	.word	246,start+246
	.word	247,start+247
	.word	248,start+248
	.word	249,start+249
	.word	250,start+250
	.word	251,start+251
	.word	252,start+252
	.word	253,start+253
	.word	254,start+254
	.word	255,start+255
	.word	256,start+256
	.word	257,start+257
	.word	258,start+258
	.word	259,start+259
	.word	260,start+260
	.word	261,start+261
	.word	262,start+262
	.word	263,start+263
	.word	264,start+264
	.word	265,start+265
	.word	266,start+266
	.word	267,start+267
	.word	268,start+268
	.word	269,start+269
	.word	270,start+270
	.word	271,start+271
	.word	272,start+272
	.word	273,start+273
	.word	274,start+274
	.word	275,start+275
	.word	276,start+276
	.word	277,start+277
	.word	278,start+278
	.word	279,start+279
	.word	280,start+280
	.word	281,start+281
	.word	282,start+282
	.word	283,start+283
	.word	284,start+284
	.word	285,start+285
	.word	286,start+286
	.word	287,start+287
	.word	288,start+288
	.word	289,start+289
	.word	290,start+290
	.word	291,start+291
	.word	292,start+292
	.word	293,start+293
	.word	294,start+294
	.word	295,start+295
	.word	296,start+296
	.word	297,start+297
	.word	298,start+298
	.word	299,start+299
