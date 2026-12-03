	.data
	.dword	1,-1,0x12345678
	.dword	ext
	.dword	lab+4, 0x80000000
	.byte	1
	.dword	2
lab:	.word	3
	.dword	lab-lab
	.extern	ext,4
	.text
	.dword	lab
