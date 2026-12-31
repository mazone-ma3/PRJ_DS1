/* ds1_va.c gcc-ia16 */

#include <i86.h>
#include <stdint.h>

//#define MK_FP(seg, off) ((uint16_t __far *)(((uint32_t)(seg) << 16) | (uint16_t)(off)))

#include "mode.h"

#ifndef DEBUG2
#include <stdio.h>
#include <conio.h>
#include <stdlib.h>
#endif

#include "inkey.h"
#include "ds1_98.h"
#include "font98.h"

#define A_KEY "Z"
#define B_KEY "X"

void poke(int a, int b, char c) {
	*((char __far *)MK_FP(a,b)) = c;
}

char peek(int a, int b) {
	return *((char __far *)MK_FP(a,b));
}
#ifdef DEBUG2
__attribute((noinline)) void outp(int adr, char data)
{
	register unsigned char  ral __asm ("ax") = data;
	register unsigned short rdx __asm ("dx") = adr;

__asm volatile(
//	"xchg %dx,%ax\n\t"
//	"out	%ax,%dx\n\t"
	"outb	%0,%1\n\t"
	:
	: "r"(ral),"r"(rdx)
	:
);
}

//#define outp outpw

// ポートへ1バイト出力
/*static inline void outp(uint16_t port, uint8_t data) {
__asm__ volatile ("out %0, %1" : : "a"(data), "Nd"(port));
}*/

/*void outpw(int adr, int data)
{
__asm volatile(
	"xchg %dx,%ax\n\t"
	"out	%ax,%dx\n\t"
);
}*/
// ポートへ2バイト出力
//static inline 
__attribute((noinline)) void outpw(uint16_t port, uint16_t val) {
	__asm__ volatile ("outw %0, %1" : : "a"(val), "Nd"(port));
}

/*int inp(int adr)
{
__asm volatile(
	"mov	%ax,%dx\n\t"
	"in	%dx,%ax\n\t"
);
}*/
// ポートから1バイト入力
//static inline 
__attribute((noinline)) uint16_t inp(uint16_t port) {
	uint16_t ret;
	__asm__ volatile ("in %1, %0" : "=a"(ret) : "Nd"(port));
	return ret;
}


void _disable(void)
{
__asm volatile(
	"cli\n\t"
);
}

void _enable(void)
{
__asm volatile(
	"sti\n\t"
);
}
#endif

//#define TVRAM_ON() 	outp(0x153, 0x51)		/* T-VRAM選択 */
//#define GVRAM_ON() 	outp(0x153, 0x54)		/* G-VRAM選択 */
#define TVRAM_ON() 	outp(0x153, 0x41)		/* T-VRAM選択 */
#define GVRAM_ON() 	outp(0x153, 0x44)		/* G-VRAM選択 */

#define CHRPAL_NO 0
#define REVPAL_NO 1
#define BGPAL_NO 2

#define FALSE 0
#define TRUE 1

#define SCREEN1 0
#define SCREEN2 1

__far unsigned char *bvram, // = (unsigned char __far *)MK_FP(0xa000, 0),
	 *rvram, // = (unsigned char __far *)MK_FP(0xb000, 0),
	 *gvram, // = (unsigned char __far *)MK_FP(0xc000, 0),
	 *ivram; // = (unsigned char __far *)MK_FP(0xd000, 0);

__far unsigned char *flame[4]
	 = {MK_FP(0xa000,0)	,MK_FP(0xb000,0),MK_FP(0xc000,0),MK_FP(0xd000,0)};

/************************************************************************/
/*		BIT操作マクロ定義												*/
/************************************************************************/

/* BITデータ算出 */
#define BITDATA(n) (1 << (n))

/* BITセット */
#define BITSET(BITNUM, NUMERIC) {	\
	NUMERIC |= BITDATA(BITNUM);		\
}

/* BITクリア */
#define BITCLR(BITNUM, NUMERIC) {	\
	NUMERIC &= ~BITDATA(BITNUM);	\
}

/* BITチェック */
#define BITTST(BITNUM, NUMERIC) (NUMERIC & BITDATA(BITNUM))

/* BIT反転 */
#define BITNOT(BITNUM, NUMERIC) {	\
	NUMERIC ^= BITDATA(BITNUM);		\
}

#define ON 1
#define OFF 0
#define ERROR 1
#define NOERROR 0

#define MAXCOLOR 16

/* R G B */
unsigned char org_pal[MAXCOLOR][3] = {
	{  0,  0,  0},
	{  0,  0,  7},
	{  7,  0,  0},
	{  7,  0,  7},
	{  0,  7,  0},
	{  0,  7,  7},
	{  7,  7,  0},
	{  7,  7,  7},
	{  0,  0,  0},
	{  0,  0, 15},
	{ 15,  0,  0},
	{ 15,  0, 15},
	{  0, 15,  0},
	{  0, 15, 15},
	{ 15, 15,  0},
	{ 15, 15, 15},
};


void get_8(unsigned short ,unsigned short ,unsigned short);
void put_8(unsigned short ,unsigned short ,unsigned short);
void g_init(void);
void term(void);

void clear(unsigned short);

void v_sync(void);

unsigned char conv_tbl[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 , 15};

/*構造体配列pattern_8の内容を画面に書き出す*/
void put_8(unsigned short x, unsigned short y, unsigned short no)
{
	unsigned short j, c;
	unsigned short *p0 = (unsigned short *)ds1_grp;

	for (j = 0; j < 16; j++){
		c = x + y * 16 * 80 + j * 80;
		*((unsigned short __far *)(unsigned char __far *)(bvram + c))
			= p0[no + j * 16 + 1024*0];
		*((unsigned short __far *)(unsigned char __far *)(rvram + c))
			= p0[no + j * 16 + 1024*1];
		*((unsigned short __far *)(unsigned char __far *)(gvram + c))
			= p0[no + j * 16 + 1024*2];
		*((unsigned short __far *)(unsigned char __far *)(ivram + c))
			 = p0[no + j * 16 + 1024*0] | p0[no + j * 16 + 1024*1] | p0[no + j * 16 + 1024*2];
	}
}

void put_8_font(unsigned short x, unsigned short y, unsigned short no)
{
	unsigned short j, c;
	unsigned short *p0 = (unsigned short *)font_grp;

	for (j = 0; j < 16; j++){
		c = x + y * 16 * 80 + j * 80;
		*((unsigned short __far *)(unsigned char __far *)(bvram + c))
			= p0[no + j * 16 + 1024*0];
		*((unsigned short __far *)(unsigned char __far *)(rvram + c))
			= p0[no + j * 16 + 1024*1];
		*((unsigned short __far *)(unsigned char __far *)(gvram + c))
			= p0[no + j * 16 + 1024*2];
		*((unsigned short __far *)(unsigned char __far *)(ivram + c))
			 = p0[no + j * 16 + 1024*0] | p0[no + j * 16 + 1024*1] | p0[no + j * 16 + 1024*2];
	}
}


__attribute((noinline)) void g_init(void)
{

#ifndef DEBUG2
	union REGS reg;
	union REGS reg_out;

	reg.h.ah = 0x2a;
	int86(0x83, &reg, &reg_out);	/* テキスト初期化 */

	reg.h.ah = 0x00;
	reg.x.bx = 0xe00e;
	reg.h.cl=4;
	reg.h.ch=4;
	int86(0x8f, &reg, &reg_out);	/* グラフィックBIOS初期化 */


#else
__asm volatile(
		"movb	$0x2a,%%ah\n\t"
		"int	$0x83\n\t"

		"movb	$0x00,%%ah\n\t"
//		";movb	$0xe00e,%%bx\n\t"
		"movw	$0x2000,%%bx\n\t"
		"movb	$0x04,%%cl\n\t"
		"movb	$0x04,%%ch\n\t"
//		";movb	$0x0f,%dl\n\t"
		"int	$0x8f\n\t"

//		";movw	%%ax,%%dx\n\t"
//		";addw	$0x30,%%dx\n\t"
//		";movb	$0,%%ah\n\t"
//		";int	$0x83\n\t"

		"movb	$0x0b,%%ah\n\t"
		"movb	$0x01,%%al\n\t"
		"int	$0x8f\n\t"
	:
	:
	:"%ah","%bx","%cx","%dx"

);
#endif


//	outpw(0x100, 0xb000);	/* none-interless Graphic-on 400dot(400line) */
//	outpw(0x100, 0xb020);	/* none-interless Graphic-on 200dot(200line) */
//	outpw(0x100, 0xb062);	/* none-interless Graphic-on 400dot(200line) */
								/* 画面ON notsingle-plane 1画面 */

	outpw(0x102, 0x0101);	/* graphic0 Width640 4dot/pixel */
								/* graphic1 Width640 4dot/pixel */

	outp(0x153, 0x44);		/* G-VRAM選択 */


	outpw(0x106, 0x00a8);	/* パレット指定画面割当て指定 */

///	outpw(0x106, 0xab90);	/* パレット指定画面割当て指定 */

//	outpw(0x106, 0xa89b);	/* パレット指定画面割当て指定 */

	outpw(0x108, 0x0000);	/* 直接色指定画面割当て設定 */

//	return;

	outpw(0x110, 0x008f);	/* 4ビットピクセル */

//	return;

	outpw(0x10a, 0);
//	outportb(0x500, 0);	/* 独立アクセス */
//	outportb(0x512, 0);	/* ブロック0 */
//	outportb(0x516, 0);	/* 書き込みプレーン選択 */

	outp(0x580, 0x10);
	outpw(0x124,0x00);	/* 透明色 GRP0 */
	outpw(0x126,0x01);	/* 透明色 GRP1 */
	outpw(0x12e,0x01);	/* 透明色 TEXT/SPRITE */
}


unsigned short __far *vram2;

__attribute((noinline)) void paint(unsigned char color)
{
	unsigned short i, j;

	GVRAM_ON();
//	vram2 = (unsigned short __far *)_MK_FP(0xa000, 0);

/*	for (i = 0; i < ((80 * 408L)); ++i){
		for(j = 0; j < 4; j++){
			*(flame[j] + i) = color;
		}
//		*(vram2 + i) = color + color *256;
	}
*/
__asm volatile(
	"push	%ax\n\t"
	"push	%bx\n\t"
	"push	%es\n\t"
	"mov	$0,%bx\n\t"
"1:\n\t"
	"mov	$0x0a000,%ax\n\t"
	"mov	%ax,%es\n\t"
	"movw	$0,%es:(%bx)\n\t"

	"mov	$0x0b000,%ax\n\t"
	"mov	%ax,%es\n\t"
	"movw	$0,%es:(%bx)\n\t"

	"mov	$0x0c000,%ax\n\t"
	"mov	%ax,%es\n\t"
	"movw	$0,%es:(%bx)\n\t"

	"mov	$0x0d000,%ax\n\t"
	"mov	%ax,%es\n\t"
	"movw	$0,%es:(%bx)\n\t"

	"add	$2,%bx\n\t"
	"cmp	$80*400,%bx\n\t"
	"jnz	1b\n\t"

	"pop	%es\n\t"
	"pop	%bx\n\t"
	"pop	%ax\n\t"
);
/*__asm__ volatile (
	"movb	$0,%%ah\n\t"
	"movw	$'P',%%dx\n\t"
	"int	$0x83\n\t"
	:
	:
	: "%ah","%dx"
);*/
}

void paint2(unsigned char color)
{
	unsigned short i, j;

	GVRAM_ON();
//	unsigned short __far *vram;
	vram2 = (unsigned short __far *)MK_FP(0xc000, 0);

	for (i = 0; i < ((80 * 408L)); ++i){
		*(vram2 + i) = color + color *256;
	}
}

void paint3(unsigned char color)
{
	unsigned short i, j;

	GVRAM_ON();
//	unsigned short __far *vram;
	vram2 = (unsigned short __far *)
		MK_FP(0xc000, 0);

	for (i = ((80 * (100L))); i < ((80 * (204L))); ++i){
		*(vram2 + i) = color + color *256;
	}
}

/*テキスト画面及びグラフィック画面の消去*/
void clear(unsigned short type)
{
	if(type & 1)
		paint(0x0);

//	if(type & 2)
//		printf("\x1b*");
}

/*終了処理*/
void term(void)
{

	paint(0);
//	paint2(0);

#ifndef DEBUG2
	union REGS reg;
	union REGS reg_out;

	reg.h.ah = 0x00;
	reg.x.bx = 0x2000;
	reg.h.cl=4;
	reg.h.ch=4;
	int86(0x8f, &reg, &reg_out);	/* グラフィックBIOS初期化 */

	reg.h.ah = 0x0a;
	int86(0x8f, &reg, &reg_out);	/* パレット初期化 */
#else
__asm volatile(
		"movb	$0x00,%%ah\n\t"
		"movw	$0x2000,%%bx\n\t"
		"movb	$0x04,%%cl\n\t"
		"movb	$0x04,%%ch\n\t"
		"int	$0x8f\n\t"

		"movb	$0x0a,%%ah\n\t"
		"int	$0x8f\n\t"
	:
	:
	:"%ah","%bx","%cx"
);
#endif

// 	outpw(0x100, 0xb020);	/* none-interless Graphic-on 400dot(400line) */
// 	outpw(0x102, 0x0101);	/* graphic0 Width640 4dot/pixel */
//	TVRAM_ON();
	outpw(0x106, 0xab89);	/* パレット指定画面割当て指定 */
	outpw(0x10c, 0x0180);	/* カラーパレットモード */
//	outpw(0x10c, 0x0110);	/* カラーパレットモード */

#ifndef DEBUG2
	reg.h.ah = 0x2a;
	int86(0x83, &reg, &reg_out);	/* テキスト初期化 */

	_disable();
	reg.h.ah = 0x0c;
	int86(0x82, &reg, &reg_out);	/* キーキュー初期化 */
	_enable();
#else
__asm volatile(
		"movb	$0x2a,%%ah\n\t"
		"int	$0x83\n\t"

		"cli\n\t"
		"movb	$0x0c,%%ah\n\t"
		"int	$0x82\n\t"
		"sti\n\t"
	:
	:
	:"%ah"
);
#endif

}


/*パレット・セット*/
void pal_set(unsigned char pal_no, unsigned short color, unsigned char red, unsigned char green,
	unsigned char blue)
{
	switch(pal_no){
		case CHRPAL_NO:
			outpw(0x300 + color * 2, (unsigned short)green * 4096 + red * 64 + blue * 2);
			break;
		case BGPAL_NO:
			outpw(0x320 + color * 2, (unsigned short)green * 4096 + red * 64 + blue * 2);
			break;
	}
}

void pal_all(unsigned char pal_no, unsigned char color[16][3])
{
	unsigned short i;
	for(i = 0; i < MAXCOLOR; i++)
		pal_set(pal_no, i, color[i][0], color[i][1], color[i][2]);
}

//パレットを暗転する。
void pal_allblack(int pal_no)
{
	char j;
	for(j = 0; j < 16; j++)
		pal_set(pal_no, j, 0, 0, 0);
}

void wait_vsync(void)
{
/* 2回見ないと誤判断する可能性がある */
//	while(!(inp(0x0040) & 0x20)); /* WAIT VSYNC */
//	while(inp(0x0040) & 0x20));
	while((inp(0x0142) & 0x40)); /* WAIT VSYNC */
	while(!(inp(0x0142) & 0x40));
}

void sys_wait(unsigned char wait)
{
	unsigned char i;
	for(i = 0; i < wait; ++i)
		wait_vsync();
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

void beep(void)
{
}

void put_chr8_text(int x, int y, char chr, char atr)
{
	__far unsigned char *vram = (__far unsigned char *)MK_FP(0xa000,0000L);

	if((x < 0) || (y < 0))
		return;
	x+=(32/8)*2;
	vram[(x + y * 80) * 2] = chr;
	vram[(x + y * 80) * 2+1] = 0;
	vram[(x + y * 80) * 2 + 0x2000] = 0xe1;
	vram[(x + y * 80) * 2 + 0x2001] = 0;
}

void put_chr8(int x, int y, int chr, char atr)
{
	if((x < 0) || (y < 0))
		return;;

	x+=(32/8)*2;
	put_8(x, y, chr);
}

void put_chr16(int x, int y, char chr) {
	put_chr8(x * 4 + 0, y * 2 + 0, chr * 2 + 0, 0x27);
	put_chr8(x * 4 + 2, y * 2 + 0, chr * 2 + 1, 0x27);

	put_chr8(x * 4 + 0, y * 2 + 1, chr * 2 + 16*16, 0x27);
	put_chr8(x * 4 + 2, y * 2 + 1, chr * 2 + 16*16+1, 0x27);
}

static unsigned short chr;

// VRAM直書き
void print_at(char x, char y, char *str) {
//	__far unsigned char  *vram = (__far unsigned char *)MK_FP(0xa000,0000L);
	x+=(32/8)*2;

	while ((chr = *(str++)) != '\0') {
		if (chr < 0x20) chr = 0x20;
		if(chr >= 'a')
			chr -= ('a'-'A');
		if(chr >= 0x30)
			chr -= 0x30;
		else
			chr = 0x10;

		put_8_font(x, y, (chr % 16) + (chr / 16) * 16 * 16);

		x+=2;
	}
}

void print_at_2(char x, char y, char *str) {
//	__far unsigned char *vram = (__far unsigned char *)MK_FP(0xa000,0000L);
	x+=(32/8)*2;

	while ((chr = *(str++)) != '\0') {
		if (chr < 0x20) chr = 0x20;
		if(chr >= 0x30)
			chr -= 0x30;
		else
			chr = 0x10;

		put_8_font(x, y, (chr % 16) + (chr / 16) * 16 * 16);

		x+=2;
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

int i;

void wait(int j) {
	for (i = 0; i < j; ++i)
		vsync();
}

void cls(void) {
	int i,j;
	clear(3);
/*	for(j = 0l; j < 24; j++)
		for(i = 0; i < 80; ++i)
			put_chr8_text(i, j, ' ', 0);*/
}

void define_tiles(void) {
}

void play_sound_effect(void) {
	beep();  // シンプルなビープ音
}

#include "inkey.h"

unsigned char keycode = 0;

unsigned char keyscan(void)
{
	unsigned char k0, k1, k8, ka, st, pd, k5, k9;
	unsigned char keycode = 0;

	k0 = inp(0x00);
	k1 = inp(0x01);
	k8 = inp(0x08);
	ka = inp(0x0a);
	k5 = inp(0x05);
	k9 = inp(0x09);
	_disable();
	outp(0x44, 0x0e);
	st = inp(0x45);
	outp(0x44, 0x0f);
	pd = inp(0x45);
	_enable();

	if(!(k5 & 0x04) || !(k9 & 0x40) || !(pd & 0x01)) /* Z,SPACE */
		keycode |= KEY_A;
	if(!(k5 & 0x01) || !(pd & 0x02)) /* X */
		keycode |= KEY_B;
//		keycode |= KEY_START;
	if(!(k1 & 0x01) || !(k8 & 0x02) || !(st & 0x01)) /* 8 */
		keycode |= KEY_UP1;
	if(!(k0 & 0x04) || !(ka & 0x02) || !(st & 0x02)) /* 2 */
		keycode |= KEY_DOWN1;

	if(!(st & 0x0c)){ /* RL */
		keycode |= KEY_START;
	}else{
		if(!(k0 & 0x10) || !(ka & 0x04) || !(st & 0x04)) /* 4 */
			keycode |= KEY_LEFT1;
		if(!(k0 & 0x40) || !(k8 & 0x04) || !(st & 0x08)) /* 6 */
			keycode |= KEY_RIGHT1;
	}
	return keycode;
}


#include "common.h"

/*メインルーチン
　初期設定とメインループ*/
#ifndef DEBUG2
void main(void)
#else
void main(void)
#endif
{
	short i, j;
	short errlv;

	bvram = (unsigned char __far *)MK_FP(0xa000, 0),
	rvram = (unsigned char __far *)MK_FP(0xb000, 0),
	gvram = (unsigned char __far *)MK_FP(0xc000, 0),
	ivram = (unsigned char __far *)MK_FP(0xd000, 0);

//	GVRAM_ON();

	g_init();
	paint(0x0);
//	paint2(0x0);
//	pal_all(BGPAL_NO, org_pal);
	pal_all(CHRPAL_NO, org_pal);

	while(inp(0x142) & 0x05);
	outp(0x142, 0x15);	/* CURDEF */
	while(inp(0x142) & 0x01);
	outp(0x146, 0x02);	/* カーソルOFF */

//	GVRAM_ON();

/*__asm__ volatile(
	"movb	$0,%%ah\n\t"
	"movw	$'D',%%dx\n\t"
	"int		$0x83\n\t"
	:
	:
	:"%ah","%dx"
);*/
	_disable();
	outp(0x44, 0x07);
	outp(0x45, 0x00);
	_enable();

//	pal_all(BGPAL_NO, org_pal);
	pal_all(CHRPAL_NO, org_pal);

//	for(;;);

#ifdef DEBUG2
	do{
#endif
		main2();

#ifdef DEBUG2
	}while(1);
#endif

	pal_allblack(CHRPAL_NO);
	pal_allblack(BGPAL_NO);

	term();
}

