/* ds1.c for llvm-mc6809 FM77AV  m@3 */
/* キャラを出す SUB CPUコマンド版 */

#include "mode.h"

#include "inkey.h"
#include "ds1_grp.h"
#include "font.h"

#define A_KEY "Z"
#define B_KEY "X"

#define disable() __asm__ volatile("orcc	#0x10\n");
#define enable() __asm__ volatile("andcc	#0xef\n");

void abort(void)
{
	for(;;);
}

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
#define PAGE 0xa

#define SUBPAT_ADR 0xa500 //a500
#define SUBPAT_ADR2 0xd500 //0xd500
#define SUBPAT_MAX 16 //64 //15

#define SIZE 80

#define X_SIZE 18
#define Y_SIZE 18

#define PARTS_X 2
#define PARTS_Y 8

volatile unsigned short vram_adr;

unsigned char i, j;

#define OPNCOM 0xFD15
#define OPNDAT 0xFD16

#define mmr ((volatile unsigned char *)0xFD80)
#define mem ((volatile unsigned char *)0x6AFF)
#define msr ((volatile unsigned char *)0xFD93)
#define keyport ((volatile unsigned char *)0xFD01)
#define opncom ((volatile unsigned char *)OPNCOM)
#define opndat ((volatile unsigned char *)OPNDAT)

volatile unsigned char msr_sv;
volatile unsigned char key, st3 = 0;

unsigned char *subram_table[SUBPAT_MAX];

__attribute__((noinline)) void keyscan_on(void)
{
__asm__ volatile(
	"jmp	_SCAN\n"
"_SUBOUT:\n"
	".byte	16\n"
	".space	1\n"
	".word	_KEYCON\n"
	".word	6\n"
	".byte	2\n"
"_KEYCON:\n"
	".space	2\n"
	".byte	0x45\n"
	".byte	0\n"
	".byte	2\n"
	".space	1\n"
"_SCAN:\n"
	"ldx	#_SUBOUT\n"
	"jsr [0xFBFA]\n"
);
}

void keyscan_off(void)
{
__asm__ volatile(
	"ldx	#_SUBOUT2\n"
	"jsr [0xFBFA]\n"
	"lda #0\n"
	"sta _KEYMODE\n"
	"bra	_ENDOFF\n"

"_SUBOUT2:\n"
	".byte	16\n"
	".space	1\n"
	".word	_KEYCON2\n"
	".word	6\n"
	".space	2\n"

"_KEYCON2:\n"
	".space	2\n"
	".byte	0x45\n"
	".byte	0x00\n"
"_KEYMODE:\n"
	".byte	0x00\n"
	".space	1\n"

"_ENDOFF:\n"
);
}

void keyrepeat_on(void)
{
__asm__ volatile(
	"jmp	_repeat\n"
"_SUBOUT3:\n"
	".byte	16\n"
	".space	1\n"
	".word	_KEYREP\n"
	".word	6\n"
	".byte	2\n"
"_KEYREP:\n"
	".space	2\n"
	".byte	0x45\n"
	".byte	4\n"
	".byte	0\n"
	".space	1\n"
"_repeat:\n"
	"ldx	#_SUBOUT3\n"
	"jsr [0xFBFA]\n"
);
}

__attribute__((noinline)) void keyrepeat_off(void)
{
__asm__ volatile(
	"jmp	_repeat2\n"
"_SUBOUT4:\n"
	".byte	16\n"
	".space	1\n"
	".word	_KEYREP2\n"
	".word	6\n"
	".byte	2\n"
"_KEYREP2:\n"
	".space	2\n"
	".byte	0x45\n"
	".byte	4\n"
	".byte	1\n"
	".space	1\n"
"_repeat2:\n"
	"ldx	#_SUBOUT4\n"
	"jsr [0xFBFA]\n"
);
}


volatile unsigned char keycode2, keyflag;

void key_sense(void)
{
//		for(;;);
//	unsigned char keycode2 = 0, old_keycode = 0;
//	while((keycode = *keyport) != old_keycode){
		keycode2 = *keyport;
		if((keycode2 == 0x4d) || (keycode2 == 0x3b)){
			BITSET(0, st3);
			BITCLR(1, st3);
		}else if((keycode2 == 0xcd) || (keycode2 == 0xbb)){
			BITCLR(0, st3);
		}else if((keycode2 == 0x51) || (keycode2 == 0x40)){
			BITSET(3, st3);
			BITCLR(2, st3);
		}else if((keycode2 == 0xd1) || (keycode2 == 0xc0)){
			BITCLR(3, st3);
		}else if((keycode2 == 0x50) || (keycode2 == 0x43)){
			BITSET(1, st3);
			BITCLR(0, st3);
		}else if((keycode2 == 0xD0) || (keycode2 == 0xc3)){
			BITCLR(1, st3);
		}else if((keycode2 == 0x4f) || (keycode2 == 0x3e)){
			BITSET(2, st3);
			BITCLR(3, st3);
		}else if((keycode2 == 0xcf) || (keycode2 == 0xbe)){
			BITCLR(2, st3);
		}else if((keycode2 == 0x2a) || (keycode2 == 0x58) || (keycode2 == 0x35)){
			BITSET(4, st3);
		}else if((keycode2 == 0xaa) || (keycode2 == 0xd8) || (keycode2 == 0xb5)){
			BITCLR(4, st3);
		}else if(keycode2 == 0x2b){
			BITSET(5, st3);
		}else if(keycode2 == 0xab){
			BITCLR(5, st3);
		}
//		old_keycode = keycode2;
//	}
}


__attribute__((noinline)) void set_key_irq(void)
{
__asm__ volatile(

"_TINIT:\n"
	"orcc	#0x10\n"
	"ldx		0xFFF8\n"
	";cmpx	#_IRQET\n"
	";beq		_TCLOSE\n"
	"stx		_IRQJP\n"
	"ldx		#_IRQET\n"
	"stx		0x0FFF8\n"

	"lda		0xFD03\n"
	"anda	#0x01\n"
	"ora	#1\n"
	"sta		0xFD02\n"

"_TCLOSE:\n"
	"bra	_ENDIRQ\n"
);
}

__attribute__((noinline)) void reset_key_irq(void)
{
__asm__ volatile(
	"orcc	#0x10\n"
	"ldx		_IRQJP\n"
	"stx		0xFFF8\n"
	"bra	_ENDIRQ\n"

"_IRQET:\n"
	";rti\n"
	";jmp		[_IRQJP]\n"

	"pshs	D,X\n"
	"lda		0xFD03\n"
	"anda	#1\n"
	";beq		_IRQRT\n"

	"jsr	key_sense\n"

"_IRQRT:\n"
	"puls	D,X\n"
	"rti\n"
	"jmp		[_IRQJP]\n"

"_IRQJP:	.space	2\n"
"_TCOUNT:	.space	1\n"
"_ENDIRQ:\n"
	"andcc	#0xEF\n"
);

}

__attribute__((noinline)) void sub_halt(void)
{
__asm__ volatile(
"_SUBHLT:\n"
	"lda	0xFD05\n"
	"bmi	_SUBHLT\n"
	"orcc	#(0x50)\n"
	"lda	#0x80\n"
	"sta	0xFD05\n"
"_LOOP:\n"
	"lda	0xFD05\n"
	"bpl	_LOOP\n" // *-3\n"
);
}

__attribute__((noinline)) void sub_disable(void)
{
	sub_halt();

//	msr_sv = *msr;
__asm__ volatile(
	"lda	0xfd93\n"
	"sta	msr_sv\n"
	"ora	#0x80\n"
	"sta	0xfd93\n"
);
//	*msr |= 0x80;
}

void sub_disable2(void)
{
	sub_halt();

//	msr_sv = *msr;
__asm__ volatile(
	"lda	0xfd93\n"
	"sta	msr_sv\n"
	"anda	#0x7f\n"
	"sta	0xfd93\n"
);
//	*msr |= 0x80;
}

__attribute__((noinline)) void sub_enable(void)
{
//	*msr = msr_sv;

__asm__ volatile(
	"lda	msr_sv\n"
	"sta	0xfd93\n"

	"ldb	0xFC80\n"
	"orb	#0x80\n"
	"stb	0xFC80\n"

	"clr	0xFD05\n"
	"andcc	#0xAF\n"
);
}

void bank1_on()
{
__asm__ volatile(
	"lda	#0x1d\n"
	"sta	0xfd8a\n"
	"lda	#0\n"
	"sta	0xa410\n"
	"lda	#0x20\n"
	"sta	0xa430\n"
);
//	mmr[PAGE] = 0x1d;
//	vram[0x410] = 0;
//	vram[0x430] = 0x20; //0x60;
}

void bank1_off(void)
{
__asm__ volatile(
	"lda	#0x1d\n"
	"sta	0xfd8a\n"
	"lda	#0\n"
	"sta	0xa410\n"
	"sta	0xa430\n"
);
//	mmr[PAGE] = 0x1d;
//	vram[0x410] = 0;
//	vram[0x430] = 0x00;
}

void vram_b_on(void)
{
__asm__ volatile(
	"lda	#0x10\n"
	"sta	0xfd8a\n"
	"inca	\n"
	"sta	0xfd8b\n"
	"inca	\n"
	"sta	0xfd8c\n"
	"inca	\n"
	"sta	0xfd8d\n"
);
//	mmr[PAGE] = 0x10;
//	mmr[PAGE+1] = 0x11;
//	mmr[PAGE+2] = 0x12;
//	mmr[PAGE+3] = 0x13;
}

void vram_r_on(void)
{
__asm__ volatile(
	"lda	#0x14\n"
	"sta	0xfd8a\n"
	"inca	\n"
	"sta	0xfd8b\n"
	"inca	\n"
	"sta	0xfd8c\n"
	"inca	\n"
	"sta	0xfd8d\n"
);
//	mmr[PAGE] = 0x14;
//	mmr[PAGE+1] = 0x15;
//	mmr[PAGE+2] = 0x16;
//	mmr[PAGE+3] = 0x17;
}

void vram_g_on(void)
{
__asm__ volatile(
	"lda	#0x18\n"
	"sta	0xfd8a\n"
	"inca	\n"
	"sta	0xfd8b\n"
	"inca	\n"
	"sta	0xfd8c\n"
	"inca	\n"
	"sta	0xfd8d\n"
);
//	mmr[PAGE] = 0x18;
//	mmr[PAGE+1] = 0x19;
//	mmr[PAGE+2] = 0x1a;
//	mmr[PAGE+3] = 0x1b;
}

void vram_off(void)
{
__asm__ volatile(
	"lda	#0x3a\n"
	"sta	0xfd8a\n"
	"inca	\n"
	"sta	0xfd8b\n"
	"inca	\n"
	"sta	0xfd8c\n"
	"inca	\n"
	"sta	0xfd8d\n"
);
//	mmr[PAGE] = 0x30+PAGE;
//	mmr[PAGE+1] = 0x31+PAGE;
//	mmr[PAGE+2] = 0x32+PAGE;
//	mmr[PAGE+3] = 0x33+PAGE;
}


void write_opn(unsigned char reg, unsigned char data)
{
	*opndat = reg;
	*opncom = 0x03;
	*opncom = 0x00;
	*opndat = data;
	*opncom = 0x02;
	*opncom = 0x00;
}

unsigned char read_opn(unsigned char reg)
{
	unsigned char data;

	*opndat = reg;
	*opncom = 0x03;
	*opncom = 0x00;
	*opncom = 0x09;
	data = *opndat;
	*opncom = 0x00;

	return data;
}

volatile unsigned char subcpu_flag = 0;

void testcd(void)
{
__asm__ volatile(
"_TESTCD:\n"
	".byte	0x3f\n"
	".space	8\n"
	".byte	0x93\n"
	".word	0xd38f\n"
	".byte	0x90\n"

	"ldx	0xd3f8\n"
	"ldu	0xd3fa\n" //#0xd3c8\n"
//	"ldx	#0xd3c8\n"

//	"lda	#8\n"
//	"sta	0xd3fa\n"
	"ldy	#8\n"

"_TESTLP:\n"
	"lda ,u\n"
	"ldb 3,u\n"
	"std 0x0000,x\n"
	"lda 1,u\n"
	"ldb 4,u\n"
	"std 0x4000,x\n"
	"lda 2,u\n"
	"ldb 5,u\n"
//	"std 0x8000,x\n"
	"std -0x8000,x\n"
//	".byte 0xed,0xc9,0x80,0x00\n"
	"leau 6,u\n"
	"leax 80,x\n"

//	"dec	0xd3fa\n"
	"leay	-1,y\n"
	"bne	_TESTLP\n"

	"rts\n"

"_ENDCD:\n"
);
}


void submov(void)
{
__asm__ volatile(
	"clra\n"
	"sta	0xfd05\n"
	"andcc	#0xaf\n"
);
}

void movcmd(void)
{
__asm__ volatile(
	"ldx	#_TESTCD\n"
	"ldy	#0xfc82\n"
"1:\n"
	"lda	,X+\n"
	"sta	,Y+\n"
	"cmpx	#_ENDCD\n"
	"bne	1b\n"
	:	/* 値が返るレジスタ変数 */
	:	/* 引数として使われるレジスタ変数 */
	:"a","x","y","memory"	/* 破壊されるレジスタ */
);
}

__attribute__((optnone))  void sub_draw(void)
{
__asm__ volatile(
	"lda	#0x3f\n"
	"sta	0xfc82\n"

	"lda	subcpu_flag\n"
	"bne	1f\n"

	"lda	#1\n"
	"sta	subcpu_flag\n"
);
	movcmd();

__asm__ volatile(
"1:\n"
);
	submov();
}

/* メインRAM->VRAM 3プレーン転送(SUB CPU) */
//__attribute__((noinline)) __attribute__((optnone)) 
void put_sub2(char *patadr)
{
	register unsigned char *rx asm ("x");

	sub_halt();

//	adr_tmp
///	rx = (unsigned char *)MAPPAT_ADR + patadr * 2 + patadr; 
	rx = (unsigned char *)(patadr); //0 + patadr * 2 + patadr); 
//	adr_tmp2 = (unsigned short *)(vram_adr);

__asm__ volatile(
//	"ldx	_adr_tmp\n"
//	"ldx	_adr_tmp\n"
//	"pshs	u\n"
	"ldy	#0xfcc8\n"
	"lda	#8\n"
"1:\n"
	"ldu	,X\n"
	"stu	,Y++\n"
	"ldu	2,X\n"
	"stu	,Y++\n"
	"ldu	4,X\n"
	"stu	,Y++\n"

	"leax	96,x\n"
//	"leay	6,y\n"

//	"cmpy	#0xfcc8+48\n"
	"deca\n"
	"bne	1b\n"

//	"ldd	_adr_tmp2\n"
	"ldd	vram_adr\n"
	"std	0xfcf8\n"
	"ldd	#0xd3c8\n"
	"std	0xfcfa\n"
//	"puls	u\n"

	:	/* 値が返るレジスタ変数 */
	:"r"(rx)	/* 引数として使われるレジスタ変数 */
	:"y","d","u","memory"	/* 破壊されるレジスタ */
);
	sub_draw();
}


/* SUB RAM->VRAM 3プレーン転送(SUB CPU) */
void put_sub3(unsigned char no)
{
	register unsigned char *rd asm("d");


//	adr_tmp = (unsigned char *)SUBPAT_ADR2 + no * PARTS_X * PARTS_Y * 3;
//	adr_tmp
	rd = subram_table[no];

	sub_halt();

asm(
//	"	ldd	_adr_tmp\n"
	"	std	0xfcfa\n"
	"	ldd	vram_adr\n"
	"	std	0xfcf8\n"

		:	/* 値が返るレジスタ変数 */
		:"r"(rd)	/* 引数として使われるレジスタ変数 */
		:"y","x"	/* 破壊されるレジスタ */
);
	sub_draw();
//	submov();
}

unsigned char jj;

/* メインRAM->SUB RAM 3プレーン転送 */
void put_chrsub_pat(unsigned short patadr, unsigned char no)
{
	register unsigned char *rx asm("x");
	register unsigned char *ry asm("y");

/*asm(
	"	jsr _sub_disable\n"
);*/
	sub_disable();

//	adr_tmp
	rx = (unsigned char *)ds1_grp + patadr * 2 + patadr; 
//	adr_tmp2
	ry = (unsigned char *)SUBPAT_ADR + no * PARTS_X * PARTS_Y * 3;

//	"	ldx _adr_tmp\n"
//	"	ldy _adr_tmp2\n"
asm(
	"	lda	#8\n"
	"	sta	jj\n"

	"	lda	#0x1d\n"
	"	sta	0xfd8a\n"
	"	inca	\n"
	"	sta	0xfd8b\n"
	"	inca	\n"
	"	sta	0xfd8c\n"
	"	inca	\n"
	"	sta	0xfd8d\n"

"1:\n"
	"	ldd ,x\n"
	"	std ,y\n"
	"	ldd 2,x\n"
	"	std 2,y\n"
	"	ldd 4,x\n"
	"	std 4,y\n"

	"	leax 96,x\n"
	"	leay 6,y\n"

	"	dec jj\n"
	"	bne 1b\n"
//	"	jsr _sub_enable\n"
		:	/* 値が返るレジスタ変数 */
		:"r"(rx),"r"(ry)	/* 引数として使われるレジスタ変数 */
		:"d"	/* 破壊されるレジスタ */
);
	sub_enable();
}


void submovec(void)
{
__asm__ volatile(
	"clra\n"
	"sta	0xfd05\n"
	"andcc	#0xaf\n"
);
}

void testcdc(void)
{
__asm__ volatile(
"_TESTCDC:\n"
	".byte	0x3f\n"
	".space	8\n"
	".byte	0x93\n"
	".word	0xd38f\n"
	".byte	0x90\n"

	"lda	#0x00\n"
	"sta	0xd004\n"
	"rts\n"

"_ENDCDC:\n"
);
}

void movecmdc(void)
{
__asm__ volatile(

	"ldx	#_TESTCDC\n"
	"ldy	#0xfc82\n"
"1:\n"
	"lda	,X+\n"
	"sta	,Y+\n"
	"cmpx	#_ENDCDC\n"
	"bne	1b\n"
	:	/* 値が返るレジスタ変数 */
	:	/* 引数として使われるレジスタ変数 */
	:"a","x","y","memory"	/* 破壊されるレジスタ */
);
}

__attribute__((noinline)) void cursor_off(void)
{
	sub_halt();
__asm__ volatile(
	"lda	#0x3f\n"
	"sta	0xfc82\n"
	"lda	#0x00\n"
	"sta	subcpu_flag\n"
);
	movecmdc();
	submovec();

//	sub_halt();
//	movcmd();
//	submovec();
}

__attribute__((noinline)) void get_key(void)
{
__asm__ volatile(
	"bra	keyg\n"
"keyin:\n"
	".byte	21\n"
	".space	1\n"
	".word	keydt\n"
	".space	2\n"
	".space	2\n"
"keydt:\n"
	".space	2\n"
"keyg:\n"
	"ldx	#keyin\n"
	"jsr	[0xfbfa]\n"
	"bcs	error\n"
	"lda	keydt+1\n"
	"sta	keyflag\n"
	"lda	keydt\n"
	"sta	keycode2\n"
	"bra	keyend\n"
"error:\n"
	"lda	#0\n"
	"sta	keyflag\n"
"keyend:\n"
);
}

void key_clear(void)
{
	while(1){
		get_key();
		if(!keyflag)
			break;
	}
}

volatile unsigned char k0, k1, k2, k3, st, st2 = 0;

volatile unsigned char sub_flag;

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

#define PRINT_MUL 1

void beep(void)
{
}

__attribute__((noinline)) __attribute__((optnone)) void put_chr8(int x, int y, char chr, char atr) {
	if((x < 0) || (y < 0))
		return;
	x += (32/8)*2;

	vram_adr = x + y * 80 * 8;

	if(chr < SUBPAT_MAX)
		put_sub3(chr);
	else
		put_sub2((char *)(ds1_grp + ((chr & 0x0f) * 2 + (chr & 0xf0) * 16)  * 3));

}

void put_chr16(int x, int y, char chr) {
	switch(chr){
	case TILE_WALL:
	case TILE_FLOOR:
		put_chr8(x * 4 + 0, y * 2 + 0, chr * 2 + 0, 0x27);
		put_chr8(x * 4 + 2, y * 2 + 0, chr * 2 + 0, 0x27);

		put_chr8(x * 4 + 0, y * 2 + 1, chr * 2 + 0, 0x27);
		put_chr8(x * 4 + 2, y * 2 + 1, chr * 2 + 0, 0x27);
		break;

	default:
		put_chr8(x * 4 + 0, y * 2 + 0, chr * 2 + 0, 0x27);
		put_chr8(x * 4 + 2, y * 2 + 0, chr * 2 + 1, 0x27);

		put_chr8(x * 4 + 0, y * 2 + 1, chr * 2 + 16, 0x27);
		put_chr8(x * 4 + 2, y * 2 + 1, chr * 2 + 17, 0x27);
		break;
	}
}

volatile char chr;

// VRAM直書き
__attribute__((noinline)) __attribute__((optnone)) void print_at(char x, char y, char *str) {
	x += (32/8);

	while ((chr = *(str++)) != '\0') {
		if (chr < 0x20) chr = 0x20;
		if(chr >= 'a')
			chr -= ('a'-'A');
		if(chr >= 0x30)
			chr -= 0x30;
		else
			chr = 0x10;

		vram_adr = (x * 2 + y * 80 * 8);
		++x;
		put_sub2((char *)(font_grp + ((chr & 0x0f) * 2 + (chr & 0xf0) * 16)  * 3));
	}
}

__attribute__((noinline)) __attribute__((optnone)) void print_at_2(char x, char y, char *str) {
	x += (32/8);

	while ((chr = *(str++)) != '\0') {
		if (chr < 0x20) chr = 0x20;
		if(chr >= 0x30)
			chr -= 0x30;
		else
			chr = 0x10;

		vram_adr = (x * 2 + y * 80 * 8);
		++x;
		put_sub2((char *)(font_grp + ((chr & 0x0f) * 2 + (chr & 0xf0) * 16)  * 3));
	}
}

void put_logo(int x, int y)
{
	print_at_2(x, y, "      i  k   ");
	print_at_2(x, y+1, " 2026 bcdefgh");
}

#define submode (unsigned char *)0xfd12

__attribute__((optnone)) void wait_vsync(void)
{
	while((*submode & 0x01)); /* WAIT VSYNC */
	while(!(*submode & 0x01));
}

// vsync
void vsync(void) {
	wait_vsync();
}

void wait(int j) {
	for (i = 0; i < j; ++i)
		vsync();
}

void cls(void) {
//	return;
	int i,j;
/*	for(j = 0l; j < 24; j++)
		for(i = 0; i < 80; ++i)
			put_chr8(i, j, ' ', 0);*/
//	return;

	sub_disable2();
__asm__ volatile(
	"LDA	#0x02	; CLSコマンド ($02)\n"
	"STA	0xFC82	; コマンド設定エリア\n"
);
	sub_enable();
}

void define_tiles(void) {
}

void play_sound_effect(void) {
	beep();  // シンプルなビープ音
}

/*void memcpy(char *dst, char *src, int size)
{
	while(size--)
		*dst++ = *src++;
	return; // 0;
}*/

unsigned char keycode = 0;

unsigned char keyscan(void)
{
	keycode = 0;
	/* ジョイスティック読み込み */
	disable();
	write_opn(15, 0x2f);
	st = ~read_opn(14);
	st2 = st3;
	enable();
	st2 = st3;

	if((st & 0x01) || (st2 & 0x01)){ /* U */
		keycode |= KEY_UP1;
	}
	if((st & 0x08) || (st2 & 0x08)){ /* R */
		keycode |= KEY_RIGHT1;
	}
	if((st & 0x02) || (st2 & 0x02)){ /* D */
		keycode |= KEY_DOWN1;
	}
	if((st & 0x04) || (st2 & 0x04)){ /* L */
		keycode |= KEY_LEFT1;
	}
	if((st & 0x10) || (st2 & 0x10)){ /* A */
		keycode |= KEY_A;
	}
	if((st & 0x20) || (st2 & 0x20)){ /* B */
		keycode |= KEY_B;
	}

	return keycode;
}

#include "common.h"

void set_se(void)
{
	disable();
	write_opn(6,127);
	write_opn(11,0);
	write_opn(12,15);
	//  PC-8801/X1の場合A(bit6)/B(bit7)ともに入力(0)
	// MSX/FM77AVではAは入力(0)Bは出力(1)
	write_opn(7,0x9c);
	 // 00011100(8ch) PC-88/X1の場合 10011100(9ch) MSX/FM77AVの場合
	write_opn(13,9);
	write_opn(10,0x10);
	enable();
}

unsigned char no;

int main(void)
{
/*__asm__ volatile(
	"LDS  #0x7FFF    ; ハードウェアスタックを$7FFFに設定\n"
	"LDU  #0x7F00\n"
	"lda #1\n"
	"sta 0xfd13\n	;サブモニタROMをAに"
);*/
	subcpu_flag = 0;

	cursor_off();

	for(no = 0; no < SUBPAT_MAX; ++no){
		unsigned short pat_tmp = (no & 0x0f) * 2 + (no & 0xf0) * 16;
		put_chrsub_pat(pat_tmp, no);
		subram_table[no] = (unsigned char *)SUBPAT_ADR2 + no * PARTS_X * PARTS_Y * 3;
	}

	/* ジョイスティック設定 */
	disable();
	write_opn(15, 0x3f);
	write_opn(7, 0xbf);
	enable();

	st3 = 0;
	st2 = 0;
	keycode = 0;

	keyscan_on();
	keyrepeat_off();
	set_key_irq();

	key_clear();
	cls();

#ifdef DEBUG2
	for(;;)
#endif
		main2();

#ifndef DEBUG2
	cls();

	vram_off();
	reset_key_irq();
	keyrepeat_on();
	keyscan_off();
	key_clear();

	for(;;);

	return 0;
#endif
}

