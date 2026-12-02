	.text
lab:	nop
	.ent	f
f:	nop
	.begin	lab 5
	.begin	lab,5
	.begin	lab
	.begin	3 4
	.begin	und 4
	.begin	und+lab 4
	.begin	lab+und 4
	.begin	(und)+lab 4
	.begin	lab-lab 4
	.bend	lab 5
	.bend	lab,5
	.bend	lab
	.bend	3 4
	.bend	und 4
	.bend	und+lab 4
	.bend	lab+und 4
	.bend	(und)+lab 4
	.end	f
