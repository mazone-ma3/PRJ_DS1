/* ds1x1.c for z88dk X1/turbo/turboZ llvm-z80版 By m@3 */
/* .com版 スタンダードモードで起動して下さい */
/* キャラを出す  */

#include "mode.h"

//#include <stdio.h>
//#include <stdlib.h>
//#include <string.h>
//#include <conio.h>

#include "ds1_pcg.h"
//#include "fontpcg.h"
#include "inkey.h"

#define A_KEY "Z"
#define B_KEY "X"

//#define MAP_ADR 0x8000
//#define PARTS_DATA (MAP_ADR+0x3c00)
//#define CHRPAT_ADR 0xC000

//#define PARTS_SIZE 0x1800
#define CHR_SIZE 0xf00

unsigned short y_table[200];

unsigned char vram_data[CHR_SIZE];
//#define VRAM_DATA_ADR vram_data

//#define PARTS_HEAD 0x3c00 /*組み合わせキャラデータの先頭番地*/
//#define BUFFSIZE 16384
//unsigned char mapdata[BUFFSIZE];

//FILE *stream[2];

#define ON 1
#define OFF 0
#define ERROR 1
#define NOERROR 0

/*
#define SIZE 80
*/
//#define X_SIZE 18
//#define Y_SIZE 18

#define PARTS_X 2
#define PARTS_Y 8
/*
#define MAP_SIZE_X 128
#define MAP_SIZE_Y 128
*/
#define OFS_X 2
#define OFS_Y 2

#define CHR_X 8
#define CHR_Y 8

unsigned char turbo = 0;
unsigned char zmode = 0;

//unsigned short vram_ofs;
//unsigned char map_data[(X_SIZE+2) * 32];
//unsigned char *WK1FD0 = (unsigned char *)0xf8d6;

#define MAXCOLOR 8

/* BRG */

unsigned char org_pal[MAXCOLOR][3] =
	{{ 0, 0, 0 },
	{ 0, 0, 15 },
	{ 15, 0, 0 },
	{ 0, 0, 0 },//	{ 15, 0, 15 },
	{ 0, 15, 0 },
	{ 0, 15, 15 },
	{ 15, 15, 0 },
	{ 15, 15, 15 },};

unsigned char org_pal2[MAXCOLOR][3] =
	{{ 0, 0, 0 },
	{ 0, 0, 15 },
	{ 15, 0, 0 },
	{ 15, 0, 15 },
	{ 0, 15, 0 },
	{ 0, 15, 15 },
	{ 15, 15, 0 },
	{ 15, 15, 15 },};

void DI(void){
__asm__ volatile(
	"DI\n\t"
);
}

void EI(void){
__asm__ volatile(
	"EI\n\t"
);
}

// 8ビットポートに出力する例
static inline void outp(unsigned short port, unsigned char val) {
	register unsigned short rbc __asm("bc") = port;
	register unsigned char ra __asm("a") = val;

    __asm__ volatile (
//        "ld bc, %0\n\t"
//        "ld a, %1\n\t"
        "out (c), %1"
        : // 出力オペランドなし
        : "r"(rbc),"r"(ra)//"r" (port), "r" (val) // 入力オペランド (%0: port, %1: val)
        : "cc"        // 破壊されるレジスタ・フラグ
    );
}


// 8ビットポートから値を読み込む関数
//static inline 
__attribute((noinline)) unsigned char inp(unsigned short port) {
	register unsigned short rbc __asm("bc") = port;
    unsigned char val;
    __asm__ volatile (
//        "ld bc, %1\n\t"       // BCレジスタにポート番号をセット
        "in a, (c)\n\t"      // ポートからAレジスタに読み込み
        "ld %0, a"           // 読み込んだ値をC側の変数（val）に渡す
        : "=r" (val)         // 出力オペランド (%0)
        : "r"(rbc)// "r" (port)         // 入力オペランド (%1)
        : "a", "cc"     // 破壊されるレジスタ・フラグ
    );
    return val;
}

void clearBuffer(void) {
//	while (kbhit()) {
//		getch(); // 押されているキーをすべて読み飛ばす
//	}
}

/* (24倍速)PCG設定 試験に出るX1ほぼまんま */
/* データを8バイトx256パターンx3プレーン=6144バイト設定 */
#define BLUE 0x15
#define RED 0x16
#define GREEN 0x17
#define MULTI 8

__attribute((noinline)) void set_pcg(unsigned char *mainram)
{
	register unsigned char *rhl __asm("hl") = mainram;

__asm__ volatile(
//	";.equ BLUE,0x15+1\n\t"
//	";.equ RED,0x16+1\n\t"
//	";.equ GREEN,0x17+1\n\t"
//	";.equ MULTI,#8 ;1だと3倍速\n\t"
//	"ld	hl, 2\n\t"
//	"add	hl, sp\n\t"
//	"ld	c, (hl)\n\t"
//	"inc	hl\n\t"
//	"ld	b, (hl)	; bc=mainram\n\t"
//	";	push	bc\n\t"
//	"ld	l,c\n\t"
//	"ld	h,b	; hl = mainram\n\t"
	"ld	(HLWORK),hl\n\t"
	"ld	bc,#0x1800\n\t"
	"ld	a,#6\n\t"
	"out	(c),a\n\t"
	"inc	bc\n\t"
	"ld	a,#18\n\t"
	"out(c),a\n\t"
	"START:\n\t"
	"ld	bc,#0x1FD0\n\t"
	"xor	a\n\t"
	"out	(c),a\n\t"
	"ld	bc,#0x3800+0x5a0\n\t"
	"ld	hl,#0x260\n\t"
	"ld	d,#0\n\t"
	"call	SETIO\n\t"
	"ld	bc,#0x2000+0x5a0\n\t"
	"ld	hl,#0x260\n\t"
	"ld	d,#0x20\n\t"
	"call	SETIO\n\t"
//	";	ld	hl,0xe200\n\t"
//	";	pop	hl\n\t"
//	";	ld	(HLWORK),hl\n\t"
	"xor	A\n\t"
	"LOOP:\n\t"
	"push	af\n\t"
	"call	SET8\n\t"
	"ld	hl,(HLWORK)\n\t"
	"call	SETPCG\n\t"
	"ld	hl,(HLWORK)\n\t"
	"ld	bc,%1;#24*%0 ;8\n\t"
	"add	hl,bc\n\t"
	"ld	(HLWORK),hl\n\t"
	"pop	af\n\t"
	"add	a,#%0;8\n\t"
	"jp	nz,LOOP\n\t"
	"ld	bc,#0x1800\n\t"
	"ld	a,#6\n\t"
	"out	(c),a\n\t"
	"inc	bc\n\t"
	"ld	a,#25\n\t"
	"out	(c),a\n\t"

	"jp	1f\n\t"
	"SET8:\n\t"
	"ld	bc,#0x3000+0x5a0\n\t"
	"ld	d,a\n\t"
	"ld	e,#%0 ;8\n\t"
	"SET80:\n\t"
	"push	bc\n\t"
	"ld	hl,#48\n\t"
	"call	SETIO\n\t"
	"pop	bc\n\t"
	"ld	hl,#80\n\t"
	"add	hl,bc\n\t"
	"ld	b,h\n\t"
	"ld	c,l\n\t"
	"inc	d\n\t"
	"dec	e\n\t"
	"jp	nz,SET80\n\t"
	"ret\n\t"
	"SETIO:\n\t"
	"out	(c),d\n\t"
	"inc	bc\n\t"
	"dec	hl\n\t"
	"ld	a,h\n\t"
	"OR	l\n\t"
	"jp	nz,SETIO\n\t"
	"ret\n\t"
	"SETPCG:\n\t"
	"ld	b,#0x15+1 ;BLUE\n\t"
	"ld	c,#0\n\t"
	"ld	d,#0x16+1 ;RED\n\t"
	"ld	e,#0x17+1 ;GREEN\n\t"
	"ld	a,#%2; 0x08*%0 ;8\n\t"
	"ex	af,af\n\t"
	"exx\n\t"
	"di\n\t"
	"ld	bc,#0x1A01\n\t"
	"VDSP0:\n\t"
	"in	a,(c)\n\t"
	"jp	p,VDSP0\n\t"
	"VDSP1:\n\t"
	"in	a,(c)\n\t"
	"jp	m,VDSP1\n\t"
	"exx\n\t"
	"ex	af,af\n\t"
	"SETP:\n\t"
	"outi\n\t"
	"ld	b,d\n\t"
	"outi\n\t"
	"ld	b,e\n\t"
	"outi\n\t"
	"ld	b,#0x15+1	;BLUE\n\t"
	"ex	af,af\n\t"
	"ld	a,#0x0b\n\t"
	"DLY:\n\t"
	"dec	a\n\t"
	"jp	nz,DLY\n\t"
	"ex	af,af\n\t"
	"inc	c\n\t"
	"dec	a\n\t"
	"jp	nz,SETP\n\t"
	"ei\n\t"
	"ret\n\t"
	"HLWORK:\n\t"
	".byte	2\n\t"
//	";	END\n\t"
	"1:\n\t"
	:
	:"i"(MULTI),"i"(MULTI*24),"i"(MULTI*8),"r"(rhl)
	:
);
}

void set_key(void)
{
__asm__ volatile(
	"ld	d,#0xe4\n\t"
	"call	SEND1\n\t"
	"call	CANW\n\t"
	"ld	d,#0\n\t"
	"call	SEND1\n\t"
	"call	CANW\n\t"
	"ld	d,#0\n\t"
	"call	SEND1\n\t"
	"call	CANW\n\t"
	:
	:
	: "d"
);
}

/* 試験に出るX1より引用 */
__attribute((noinline)) void get_key(unsigned char *data, unsigned short num)
{
	register unsigned char *rde __asm("de") = data;
	register unsigned short rbc __asm("bc") = num;

__asm__ volatile(
//	"ld	hl, #2\n\t"
//	"add	hl, sp\n\t"
//	"ld	e,(hl)\n\t"
//	"inc	hl\n\t"
//	"ld	d,(hl)	; de = data\n\t"
//	"inc	hl\n\t"
//	"ld	c, (hl)\n\t"
//	"inc	hl\n\t"
//	"ld	b, (hl)	; bc = num\n\t"
	"FM49:	ei\n\t"
	"ex	de,hl\n\t"
	"ld	d,(hl)\n\t"
	"inc	hl\n\t"
	"ld	e,c\n\t"
	"call	SEND1\n\t"
	"call	CANW\n\t"
	"di\n\t"
	"dec	e\n\t"
	"FM49LP:	call	GET1\n\t"
	"ld	(hl),d\n\t"
	"inc	hl\n\t"
	"dec	e\n\t"
	"jr	nz,FM49LP\n\t"
	"ei\n\t"
	"jr 2f\n\t"
	"SEND1:	call	CANW\n\t"
	"ld	bc,#0x1900\n\t"
	"out	(c),d\n\t"
	"jr 2f\n\t"
	"GET1:	call	CANR\n\t"
	"ld	bc,#0x1900\n\t"
	"in	d,(c)\n\t"
	"jr 2f\n\t"
	"CANW:	ld	bc,#0x1a01\n\t"
	"CANWLP:	in	a,(c)\n\t"
	"and	0x40\n\t"
	"jr	nz,CANWLP\n\t"
	"jr 2f\n\t"
	"CANR:	ld	bc,#0x1a01\n\t"
	"CANRLP:	in	a,(c)\n\t"
	"and	0x20\n\t"
	"jr	nz,CANRLP\n\t"
//	";jr 2f\n\t"
"2:\n\t"
	:
	:"r"(rde),"r"(rbc)
	:
);
}

short pat_tmp;
unsigned char no;

unsigned char chr_tbl[8][4] = {
		{0, 1, 0 + 16, 1 + 16},
		{2, 3, 2 + 16, 3 + 16},
		{4, 5, 4 + 16, 5 + 16},
		{6, 7, 6 + 16, 7 + 16},
		{8, 9, 8 + 16, 9 + 16},
		{10, 11, 10 + 16, 11 + 16},
		{12, 13, 12 + 16, 13 + 16},
		{14, 15, 14 + 16, 15 + 16},
};
unsigned char dir = 2, dir2 = 0, i, j;

//#define VRAM_MACRO(X,Y) (X + (Y / 8) * 80 + (Y & 7) * 0x800)
//#define VRAM_MACRO(X,Y) (X + y_table[Y])
//unsigned char data2[3*2*8]; //[3][2][8];

/* 3プレーン転送 */
/* 0x4000,0x8000,0xc000 */
unsigned char adr_tmp2_x, adr_tmp2_y;

void put_chrx1_pat(unsigned short patadr) //__sdcccall(1)
{
	register unsigned short rhl __asm("hl") = patadr;

//	unsigned short adr_tmp;
//	unsigned char *adr_tmp, *adr_tmp3 = data2;
//	unsigned short ii,jj;
/*
//	adr_tmp = CHRPAT_ADR + patadr * 2 + patadr;
	adr_tmp = &vram_data[patadr * 2 + patadr];
	for(jj = 0 ; jj < PARTS_Y; ++jj){*/
//		DI();
//		outp(0x1fd0, *WK1FD0 | 0x10); /* BANK1 */
//		outp(0x1fd0, 0x10); /* BANK1 */
/*		for(ii = 0 ; ii < PARTS_X; ++ii){
//			data2[0][ii][jj] = inp(adr_tmp++);
//			data2[1][ii][jj] = inp(adr_tmp++);
//			data2[2][ii][jj] = inp(adr_tmp++);
//			data2[0][ii][jj] = (*adr_tmp++);
//			data2[1][ii][jj] = (*adr_tmp++);
//			data2[2][ii][jj] = (*adr_tmp++);
			(*adr_tmp3++) = (*adr_tmp++);
			(*adr_tmp3++) = (*adr_tmp++);
			(*adr_tmp3++) = (*adr_tmp++);
		}
		adr_tmp += (32 * 3 - PARTS_X * 3);*/
//		outp(0x1fd0, *WK1FD0); /* 元に戻す */
//		outp(0x1fd0, 0); /* 元に戻す */
//		EI();
//	}
__asm__ volatile(
//	"ld	hl,%0\n\t"
	"ld	c,l\n\t"
	"ld	b,h\n\t"
	"add	hl,bc\n\t"
	"add	hl,bc\n\t"
	"ld	bc,_vram_data;\n\t"
	"add	hl,bc\n\t"
	"push	hl\n\t"
	:
	: "r"(rhl)
	:
);
/*
	ld	de,_data2
	ld	c,PARTS_Y
patloop1:
	ld	b,PARTS_X
patloop2:
	push	bc
	ldi
	ldi
	ldi
	pop	bc
	djnz patloop2
	push	de
	ld	de,32*3-PARTS_X*3
	add	hl,de
	pop	de
	dec	c
	jr	nz,patloop1
__endasm;
*/
//	adr_tmp2 = VRAM_MACRO(((OFS_X - 1 + i) * PARTS_X), ((OFS_Y - 1 + j) * PARTS_Y));
	adr_tmp2_x = ((OFS_X - 1 + i) * PARTS_X);
	adr_tmp2_y = ((OFS_Y - 1 + j) * PARTS_Y);

/*	adr_tmp3 = data2;
	for(jj = 0 ; jj < PARTS_Y; ++jj){
		adr_tmp2 = VRAM_MACRO(((OFS_X - 1 + i) * PARTS_X), ((OFS_Y - 1 + j) * PARTS_Y + jj));
		for(ii = 0 ; ii < PARTS_X; ++ii){
//			outp(0x4000 + adr_tmp2, data2[0][ii][jj]);
//			outp(0x8000 + adr_tmp2, data2[1][ii][jj]);
//			outp(0xc000 + adr_tmp2, data2[2][ii][jj]);
			outp(0x4000 + adr_tmp2, (*adr_tmp3++));
			outp(0x8000 + adr_tmp2, (*adr_tmp3++));
			outp(0xc000 + adr_tmp2, (*adr_tmp3++));
			++adr_tmp2;
		}
	}*/
__asm__ volatile(
	";	ld	de,_data2\n\t"
	"pop	de\n\t"
	"ld	c,0 ;%1\n\t"
	"patloop3:\n\t"
	"push	bc\n\t"
	"ld	a,(_adr_tmp2_y)\n\t"
	"add	a,c\n\t"
	"ld	c,a\n\t"
	"ld	b,0\n\t"
	"ld	hl,_y_table\n\t"
	"add	hl,bc\n\t"
	"add	hl,bc\n\t"
	"ld	c,(hl)\n\t"
	"inc	hl\n\t"
	"ld	b,(hl)\n\t"
	"ld	a,(_adr_tmp2_x)\n\t"
	"ld	l,a\n\t"
	"ld	h,0\n\t"
	"add	hl,bc\n\t"
	"pop	bc\n\t"
	"ld	b,%0\n\t"
	"patloop4:\n\t"
	"push	bc\n\t"
	"push	hl\n\t"
	"ld	c,l\n\t"
	"ld	b,h\n\t"
	"ld	hl,#0x4000\n\t"
	"add	hl,bc\n\t"
	"ld	c,l\n\t"
	"ld	b,h\n\t"
	"ld	a,(de)\n\t"
	"inc	de\n\t"
	"out (c),a\n\t"
	"ld	hl,#0x4000\n\t"
	"add	hl,bc\n\t"
	"ld	c,l\n\t"
	"ld	b,h\n\t"
	"ld	a,(de)\n\t"
	"inc	de\n\t"
	"out (c),a\n\t"
	"ld	hl,#0x4000\n\t"
	"add	hl,bc\n\t"
	"ld	c,l\n\t"
	"ld	b,h\n\t"
	"ld	a,(de)\n\t"
	"inc	de\n\t"
	"out (c),a\n\t"
	"pop	hl\n\t"
	"inc	hl\n\t"
	"pop	bc\n\t"
	"djnz patloop4\n\t"
	"ld	hl,32*3-%0*3\n\t"
	"add	hl,de\n\t"
	"ex	de,hl\n\t"
	"inc	c\n\t"
	"ld	a,c\n\t"
	"cp	%1\n\t"
	"jr	nz,patloop3\n\t"
	:
	:"i"(PARTS_X),"i"(PARTS_Y)
	:
);
}
/*
void pat_sub(void)
{
//	outp(0x3000 + vram_ofs, no * 2);
//	outp(0x3000 + vram_ofs+1, no * 2 +1);
__asm__ volatile(
	"ld	bc,(_vram_ofs)\n\t"
	"ld	a,(_no)\n\t"
	"sla	a\n\t"
	"out (c),a\n\t"
	"inc	bc\n\t"
	"inc	a\n\t"
	"out	(c),a\n\t"
);
}*/
/*
void pat_sub2(void)
{
	outp(0x2000 + vram_ofs, 0x27);
	outp(0x2000 + vram_ofs+1, 0x27);
}*/
/*
void chr_sub(void)
{
	unsigned char no2 = chr_tbl[dir * 2 + dir2][(i - CHR_X) + (j - CHR_Y) * 2];

	put_chrx1_pat((no2 & 0x0f) * 2 + (no2 & 0xf0) * 16);

	pat_sub();
}
*/
/*パレット・セット*/
void pal_set_text(unsigned char pal_no, unsigned char color, unsigned char red, unsigned char green,
	unsigned char blue)
{
	outp(0x1fb9 - 1 + color, green / 4 * 16 + red / 4 * 4 + blue / 4);
}

void pal_set(unsigned char pal_no, unsigned char color, unsigned char red, unsigned char green,
	unsigned char blue)
{
	unsigned short adr1, adr2;
	adr1 = (color & 0x04) / 4 * 16 * 8 + (color & 0x02) / 2 * 8;
	adr2 = (color & 0x01) * 16 * 8;
	outp(0x1000 + adr1, adr2 + blue);
	outp(0x1100 + adr1, adr2 + red);
	outp(0x1200 + adr1, adr2 + green);

	if(color)
		pal_set_text(pal_no, color, red, green, blue);
}

void pal_all(unsigned char pal_no, unsigned char color[MAXCOLOR][3])
{
	unsigned short j;
	unsigned short adr1, adr2;
	for(j = 0; j < 4096; j++){
		adr1 = (j & 0xf00) / 256 * 16 + (j & 0xf0) / 16;
		adr2 = (j & 0x0f) * 16;
		outp(0x1000 + adr1, adr2 + j & 0x0f);
		outp(0x1100 + adr1, adr2 + (j & 0xf0) / 16);
		outp(0x1200 + adr1, adr2 + (j & 0xf00) / 256);
	}
}

void pal_all_text(unsigned char pal_no, unsigned char color[MAXCOLOR][3])
{
	for(j = 1; j < MAXCOLOR; j++)
		pal_set_text(pal_no, j, color[j][0], color[j][1], color[j][2]);
}

void wait_vsync(void)
{
	while(!(inp(0x1a01) & 0x80)); /* WAIT VSYNC */
	while((inp(0x1a01) & 0x80));
}

void sys_wait(unsigned char wait)
{
	unsigned char i;
	for(i = 0; i < wait; ++i)
		wait_vsync();
}

//value < 0 黒に近づける。
//value = 0 設定した色
//value > 0 白に近づける。
void set_constrast(int value, unsigned char org_pal[MAXCOLOR][3], int pal_no)
{
	int j, k;
	int pal[3];

	for(j = 0; j < MAXCOLOR; j++){

		for(k = 0; k < 3; k++){
			if(value > 0)
				pal[k] = org_pal[j][k] + value;
			else if(value < 0)
				pal[k] = org_pal[j][k] * (15 + value) / 15;
			else
				pal[k] = org_pal[j][k];
			if(pal[k] < 0)
				pal[k] = 0;
			else if(pal[k] > 15)
				pal[k] = 15;
		}

//		DI();
//		wait_vsync();
//		outp(0x1fb0, 0x90);	/* 多色モード */
//		outp(0x1fc5, 0x80);	/* グラフィックパレットアクセスON */

		pal_set(pal_no, j, pal[0], pal[1], pal[2]);

//		outp(0x1fc5, 0x0);
//		outp(0x1fb0, 0x0);
//		EI();
	}

}

//wait値の速度で黒からフェードインする。
void fadeinblack(unsigned char org_pal[MAXCOLOR][3], int pal_no, int wait)
{
	int j;

	for(j = -15; j <= 0; j++){
		sys_wait(wait);
		set_constrast(j, org_pal, pal_no);
	}
}

//wait値の速度で黒にフェードアウトする。
void fadeoutblack(unsigned char org_pal[MAXCOLOR][3], int pal_no, int wait)
{
	int j;

	for(j = 0; j != -16; j--){
		sys_wait(wait);
		set_constrast(j, org_pal, pal_no);
	}
}

//wait値の速度で白にフェードアウトする。
void fadeoutwhite(unsigned char org_pal[MAXCOLOR][3], int pal_no, int wait)
{
	int j;

	for(j = 0; j < 16; j++){
		sys_wait(wait);
		set_constrast(j, org_pal, pal_no);
	}
}

//パレットを暗転する。
void pal_allblack(int pal_no)
{
	short j;
	unsigned short adr1, adr2;

	for(j = 0; j < 4096; j++){
		adr1 = (j & 0xf00) / 256 * 16 + (j & 0xf0) / 16;
		adr2 = (j & 0x0f) * 16;
		outp(0x1000 + adr1, adr2 | 0x00);
		outp(0x1100 + adr1, adr2 | 0x00);
		outp(0x1200 + adr1, adr2 | 0x00);
	}

	for(j = 1; j < 8; j++)
		outp(0x1fb9 - 1 + j, 0);
}

unsigned char data_buf[5];

unsigned char k0, k1, k2, k3, st, data_no;
unsigned char k0_old, k1_old, k2_old;
//unsigned short data, data_tmp;
//unsigned char *data, *data_tmp;

//unsigned char pat_no;
//unsigned short pat_adr;
//unsigned char *pat_adr;
//unsigned char x = 165, y = 30,xx, yy, old_x = 255, old_y = 255, k;

//unsigned short vram_ofs_tmp;

//unsigned char old_map_data[(X_SIZE + 2) * 32];
//unsigned char sub_flag;
//unsigned char *map_adr;
//unsigned char *old_map_adr;

unsigned char fadeflag = 0;


__attribute((optnone)) unsigned char check_turbo(void)
{
	unsigned char val;

__asm__ volatile(
	"ld	h,#0\n\t"
	"ld	l,#0\n\t"
	"ld	b, 0x1f\n\t"
	"ld	c, 0xa0			; 本体側のCTC($1fa0)があればturbo\n\t"
	"ld	a,7 ;00000111B\n\t"
	"out	(c), a\n\t"
	"out	(c), c\n\t"
	"in	a, (c)\n\t"
	"xor	c\n\t"
	"ld a,0\n\t"
	"jr	nz,CHKEND\n\t"
	"ld	a,1\n\t"
	"CHKEND:\n\t"
	"ld	%0,a\n\t"
	: "=r" (val)         // 出力オペランド (%0)
	:
	:
);
	return val;
}

/* BNN X1-Techknowより */

unsigned char hireso[12] = {
	0x6B,0x50,0x59,0x88,0x1B,0x00,0x19,0x1A,0x00,0x0F,0x00,0x00	//80line
//	0x35,0x28,0x2d,0x84,0x1B,0x00,0x19,0x1A,0x00,0x0F,0x00,0x00	//40line
};
unsigned char lowreso[12] = {
	0x6F,0x50,0x59,0x38,0x1F,0x02,0x19,0x1C,0x00,0x07,0x00,0x00	//80line
//	0x37,0x28,0x2d,0x34,0x1F,0x02,0x19,0x1C,0x00,0x07,0x00,0x00	//40line
};

void set_hireso(void)
{
	unsigned char i;
	for(i = 0; i < 12; ++i){
		outp(0x1800,i);
		outp(0x1801,hireso[i]);
	}
//	outp(0x1fd0, 0x03);
//	outp(0x1a03, 0x0c);	/* 80行 */
}

void set_lowreso(void)
{
	unsigned char i;
	for(i = 0; i < 12; ++i){
		outp(0x1800,i);
		outp(0x1801,lowreso[i]);
	}
//	outp(0x1fd0, 0x00);
//	outp(0x1a03, 0x0c);	/* 80行 */
}

enum {
	TILE_WALL,   // 壁
	TILE_FLOOR,   // 床
	TILE_PLAYER,   // プレイヤー
	TILE_NORMAL,   // 通常パネル（S） - シンプルブロック
	TILE_GRAVITY,   // 重力パネル（B） - 下向き矢印付き
	TILE_GOAL,   // ゴール
	TILE_HOLLOW,  // 格子状の壁
	TILE_SLIME   // スライム
};

#define PRINT_MUL 2

void VPOKE(short vram, char data)
{
	unsigned short adr = (unsigned short)vram;
	outp(0x3000 + adr, data);
}

void fill_vram(int size, char pattern)
{
	short adr = 0; //(char *)BASE_ADDRESS;
	while(size--)
		VPOKE(adr++, pattern);
}

void beep(void)
{
}

void put_chr8(int x, int y, char chr, char atr) {
	if((x < 0) || (y < 0))
		return;
	x+=(32/8)*2;
	VPOKE(x + y * 80, chr);
	outp(0x2000 + x + y * 80, atr);
}

void put_chr16(int x, int y, char chr) {
	put_chr8(x * 4 + 0, y * 2 + 0, chr * 4 + 0, 0x27);
	put_chr8(x * 4 + 1, y * 2 + 0, chr * 4 + 1, 0x27);

	put_chr8(x * 4 + 2, y * 2 + 0, chr * 4 + 2, 0x27);
	put_chr8(x * 4 + 3, y * 2 + 0, chr * 4 + 3, 0x27);


	put_chr8(x * 4 + 0, y * 2 + 1, chr * 4 + 32, 0x27);
	put_chr8(x * 4 + 1, y * 2 + 1, chr * 4 + 33, 0x27);

	put_chr8(x * 4 + 2, y * 2 + 1, chr * 4 + 34, 0x27);
	put_chr8(x * 4 + 3, y * 2 + 1, chr * 4 + 35, 0x27);
}

// VRAM直書き
void print_at(int x, int y, char *str) {
	char chr;
	while ((chr = *(str++)) != '\0') {
		if (chr < 0x20) chr = 0x20;
//		put_chr8(x++, y, chr, 0x87);
//		put_chr8(x++, y, chr, 0x87);;

		if(chr >= 'a')
			chr -= ('a'-'A');
		if(chr >= 0x30)
			chr -= 0x30;
		else
			chr = 0x10;

		put_chr8(x++, y, chr*2 + 128, 0x27);
		put_chr8(x++, y, chr*2 + 129, 0x27);
	}
}

void print_at_2(int x, int y, char *str) {
	char chr;
	while ((chr = *(str++)) != '\0') {
		if (chr < 0x20) chr = 0x20;
//		put_chr8(x++, y, chr, 0x87);
//		put_chr8(x++, y, chr, 0x87);;

		if(chr >= 0x30)
			chr -= 0x30;
		else
			chr = 0x10;

		put_chr8(x++, y, chr*2 + 128, 0x27);
		put_chr8(x++, y, chr*2 + 129, 0x27);
	}
}

void put_logo(int x, int y)
{
	print_at_2(x, y, "      i  k   ");
	print_at_2(x, y+1, " 2026 bcdefgh");
}

// vsync
void vsync(void) {
	wait_vsync();
}

void wait(int j) {
	for (i = 0; i < j; ++i)
		vsync();
}

unsigned short vram_ofs;
#define SIZE 80

void cls(void) {
	int i,j;
/*	for(j = 0l; j < 24; j++)
		for(i = 0; i < 80; ++i)
			put_chr8(i, j, ' ', 0);*/

	DI();

if(zmode){
__asm__ volatile(
	"push	bc\n\t"
	"push	af\n\t"
	"ld	bc,#0x1fd0\n\t"
	"ld	a,#0x10\n\t"
	"out	(c),a\n\t"
	"ld	bc,#0x1a03\n\t"
	"ld	a,#0x0b\n\t"
	"out	(c),a\n\t"
	";	ld	a,#0x0a\n\t"
	"dec	a\n\t"
	"out	(c),a\n\t"
	"ld	bc,0\n\t"
	"1:\n\t"
//	";	ld	a, 0x00	; color\n\t"
//	";	xor	a\n\t"
	"xor	a\n\t"
	"out	(c),a\n\t"
	"inc	bc\n\t"
	"ld	a,b\n\t"
	"cp	0x40\n\t"
	"jr	nz,1b\n\t"
	"in	a,(c)\n\t"
);

	if(!(inp(0x1ff0) & 0x01)){
//		set_hireso();
		outp(0x1fd0, 0x03);
	}else{
		outp(0x1fd0, 0x00);
	}

/*	ld	bc,#0x1fd0
	xor	a
;	ld	a,0x0
	out	(c),a*/
__asm__ volatile(
	"pop	af\n\t"
	"pop	bc\n\t"
);
}

__asm__ volatile(
	"push	bc\n\t"
	"push	af\n\t"
	"ld	bc,#0x1a03\n\t"
	"ld	a,#0x0b\n\t"
	"out	(c),a\n\t"
	";	ld	a,#0x0a\n\t"
	"dec	a\n\t"
	"out	(c),a\n\t"
	"ld	bc,0\n\t"
	"loop:\n\t"
	";	ld	a, 0x00	; color\n\t"
	"xor	a\n\t"
	"out	(c),a\n\t"
	"inc	bc\n\t"
	"ld	a,b\n\t"
	"cp	0x40\n\t"
	"jr	nz,loop\n\t"
	"in	a,(c)\n\t"
	"pop	af\n\t"
	"pop	bc\n\t"
);

//	chr = inp(0);
//	inp(0);
/*
	for(j = 0; j < 25; ++j){
		for(i = 0; i < 80; ++i){
			vram_ofs = i + j * SIZE;
			outp(0x2000 + vram_ofs, 0);
			outp(0x3000 + vram_ofs, 0);
		}
	}
*/
__asm__ volatile(
	"ld	bc,#0x2000\n\t"
	"1:\n\t"
	"xor	a\n\t"
	"out	(c),a\n\t"
	"ld	hl,#0x1000\n\t"
	"add	hl,bc\n\t"
	"ld	c,l\n\t"
	"ld	b,h\n\t"
	"out	(c),a\n\t"
	"ld	hl,#-0x1000+1\n\t"
	"add	hl,bc\n\t"
	"ld	c,l\n\t"
	"ld	b,h\n\t"
	"ld	a,b\n\t"
	"cp	0x27\n\t"
	"jr	nz,1b\n\t"
	"ld	a,c\n\t"
	"cp	0xd0\n\t"
	"jr	nz,1b\n\t"
);

	EI();

}

unsigned char keycode = 0;

unsigned char keyscan(void)
{
	keycode = 0;
	if(turbo){
		k0_old = k0;
		k1_old = k1;
		k2_old = k2;

		data_buf[0]=0xe3;
		get_key(data_buf, 4);

		k0 = data_buf[1];
		k1 = data_buf[2];
		k2 = data_buf[3];
		k3 = 0;

		data_buf[0]=0xe6;
		get_key(data_buf, 3);
		if((k0 == k0_old) && (k1 == k1_old) && (k2 == k2_old)){
			k3 = data_buf[2];
		}
	}else{
		data_buf[0]=0xe6;
		get_key(data_buf, 3);
		k3 = data_buf[2];
	}

	DI();
	outp(0x1c00,14);
	st = inp(0x1b00);
	EI();

	if((k1 & 0x10) || (k3 == 30) || (k3 == 56) || !(st & 0x01)){ /* 8 */
		keycode |= KEY_UP1;
	}
	if((k1 & 0x02) || (k3 == 28) || (k3 == 54) || !(st & 0x08)){ /* 6 */
		keycode |= KEY_RIGHT1;
	}
	if((k1 & 0x08) || (k3 == 31) || (k3 == 50) || !(st & 0x02)){ /* 2 */
		keycode |= KEY_DOWN1;
	}
	if((k1 & 0x40) || (k3 == 29) || (k3 == 52) || !(st & 0x04)){ /* 4 */
		keycode |= KEY_LEFT1;
	}
	if((k0 & 0x04) || (k2 & 0x02) || (k3 == 32)  || (k3 == 122) || !(st & 0x20)){ /* Z,SPACE */
		keycode |= KEY_A;
	}
	if((k0 & 0x02) || (k3 == 120) || !(st & 0x40)){ /* X */
		keycode |= KEY_B;
	}
	return keycode;
}

void define_tiles(void) {
}

void play_sound_effect(void) {
	beep();  // シンプルなビープ音
}

#include "common.h"

int main(void)
{
	for(i = 0; i < 200; ++i){
		y_table[i] = ((i / 8) * 80 + (i & 7) * 0x800);
	}

	outp(0x1a03, 0x0c);	/* 80行 */
	set_lowreso();
	set_pcg(ds1_pcg);
	if(!(inp(0x1ff0) & 0x01)){
		set_hireso();
		outp(0x1fd0, 0x03);
	}

	/* Change Pallet */
/*	outp(0x1000, 0xa2);
	outp(0x1100, 0xc4);
	outp(0x1200, 0xf0);
*/
	/* Priority */
	outp(0x1300, 0xfe);

	outp(0x1fb0, 0x90);	/* 多色モード */
	if(inp(0x1fb0) == 0x90){
		zmode = 1;
		outp(0x1fc5, 0x80);	/* グラフィックパレットアクセスON */
//		pal_allblack(0);
	}
/*
	for(i = 0; i < X_SIZE - 2; ++i){
		for(j = 0; j < Y_SIZE - 2; ++j){
			vram_ofs = (OFS_X + i) * PARTS_X + (OFS_Y + j) * SIZE;
			pat_sub2();
		}
	}
*/
	if(zmode){
		outp(0x1fc0, 0x01);	/* 多色モードプライオリティ */
//		outp(0x1fe0, 0);
	}

	k0 = 0;
	k1 = 0;
	k2 = 0;

/*	outp(0x1fa0, 0x07);
	outp(0x1fa0, 0xa0);
	if((inp(0x1fa0) ^ 0xa0)){
		turbo = 1;
	}*/
	turbo = check_turbo();
//	if(!turbo)
	set_key();

	cls();

/*	do{*/
#ifdef DEBUG2
	for(;;)
#endif
		main2();

#ifndef DEBUG2
/*		if(fadeflag == 0){
			fadeflag = 1;
			if(inp(0x1fb0) == 0x90){
				fadeinblack(org_pal, 0, 3);
			}
		}

	}while(!(k2 & 0x80) && (k3 != 27));*/
//	printf("End.\n");

	if(zmode){
		fadeoutblack(org_pal, 0, 3);
//		outp(0x1fb0, 0x90);	/* 多色モード */
//		outp(0x1fc5, 0x80);	/* グラフィックパレットアクセスON */
//		pal_all(0, org_pal2);
		pal_all_text(0, org_pal2);
//		for(j = 1; j < 8; j++)
//			outp(0x1fb9 - 1 + j, 255);
		set_constrast(0, org_pal2, 0);

		outp(0x1fc5, 0x0);
		outp(0x1fb0, 0x0);
	}
	cls();

	/* Pallet */
	outp(0x1000, 0xaa);
	outp(0x1100, 0xcc);
	outp(0x1200, 0xf0);

	/* Priority */
	outp(0x1300, 0x00);

	clearBuffer();
#endif
	return NOERROR;
}


