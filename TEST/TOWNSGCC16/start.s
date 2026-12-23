	.code16
	.arch i8086

	.equ IO_PIC_PRIMARY_ICW1,          0x0000
	.equ IO_PIC_PRIMARY_ICW2_3_4_OCW,  0x0002
	.equ IO_PIC_SECONDARY_ICW1,        0x0010
	.equ IO_PIC_SECONDARY_ICW2_3_4_OCW,0x0012

	.equ IO_PIC_PRIMARY_OCW2,          0x0000
	.equ IO_PIC_PRIMARY_MASK,          0x0002
	.equ IO_PIC_SECONDARY_OCW2,        0x0010
	.equ IO_PIC_SECONDARY_MASK,        0x0012

	.equ NUM_INTS,                     32

	.globl _c_start_
	.globl set_int41
	.globl key_matrix
	.extern main_c_

	.section .text
	.align 1

start_:
_c_start_:
	# 1. セグメントの同期
	# 全セグメントが地続きでロードされている前提
	movw	%cs, %ax
	movw	%ax, %ds
	movw	%ax, %es
	movw	%ax, %ss

#	movw	$0x0200, %ax
#	movw	%ax, %ss
	# SPはIPLの設定を引き継ぐか、ここで再設定
#	movw	$0xffff, %sp

#	call	set_int41_

	# 2. BSS(未初期化領域)のクリア (必要なら)
	/* .bss 領域を 0 埋め（リンカスクリプトで __bss_start / __bss_end を定義する前提） */
	movw	$__bss_start, %di
	movw	$__bss_end, %cx
	cmpw	%di, %cx
	jbe	.Lbss_done
	subw	%di, %cx        /* バイト数 = __bss_end - __bss_start */
	xorb	%al, %al
	cld
	rep stosb               /* DS:DI から CX バイト分を 0 で埋める */

.Lbss_done:


	# 3. C言語のメインを呼び出す
	call	main_c

	# 4. 戻ってきたら無限ループ
exit_loop:
	hlt
	jmp	exit_loop


set_int41:
INTAEH_INIT:
	# IF=0 because it is called from INT AEH handler.

	movb	$0x19, %al
	movw	$IO_PIC_PRIMARY_ICW1, %dx
	outb	%al, %dx
	movw	$0x006c, %dx
	outb	%al, %dx	# 1μ秒ウェイト
	cmc
	cmc

	movb	$0x40, %al
	movw	$IO_PIC_PRIMARY_ICW2_3_4_OCW, %dx
	outb	%al, %dx
	movw	$0x006c, %dx
	outb	%al, %dx	# 1μ秒ウェイト
	cmc
	cmc

	movb	$0x80, %al
	movw	$IO_PIC_PRIMARY_ICW2_3_4_OCW, %dx
	outb	%al, %dx
	movw	$0x006c, %dx
	outb	%al, %dx	# 1μ秒ウェイト
	cmc
	cmc

	movb	$0x1d, %al
	movw	$IO_PIC_PRIMARY_ICW2_3_4_OCW, %dx
	outb	%al, %dx
	movw	$0x006c, %dx
	outb	%al, %dx	# 1μ秒ウェイト
	cmc
	cmc

	movb	$0xff, %al
	movw	$IO_PIC_PRIMARY_ICW2_3_4_OCW, %dx
	outb	%al, %dx
	movw	$0x006c, %dx
	outb	%al, %dx	# 1μ秒ウェイト
	cmc
	cmc

	movb	$0x19, %al
	outb	%al, $IO_PIC_SECONDARY_ICW1
	outb	%al, %dx
	movw	$0x006c, %dx
	outb	%al, %dx	# 1μ秒ウェイト
	cmc
	cmc

	movb	$0x48, %al
	movw	$IO_PIC_SECONDARY_ICW2_3_4_OCW, %dx
	outb	%al, %dx
	movw	$0x006c, %dx
	outb	%al, %dx	# 1μ秒ウェイト
	cmc
	cmc

	movb	$0x87, %al
	movw	$IO_PIC_SECONDARY_ICW2_3_4_OCW, %dx
	outb	%al, %dx
	movw	$0x006c, %dx
	outb	%al, %dx	# 1μ秒ウェイト
	cmc
	cmc

	movb	$0x19, %al
	movw	$IO_PIC_SECONDARY_ICW2_3_4_OCW, %dx
	outb	%al, %dx
	movw	$0x006c, %dx
	outb	%al, %dx	# 1μ秒ウェイト
	cmc
	cmc

	movb	$0xff, %al
	movw	$IO_PIC_SECONDARY_ICW2_3_4_OCW, %dx
	outb	%al, %dx
	movw	$0x006c, %dx
	outb	%al, %dx	# 1μ秒ウェイト
	cmc
	cmc

	# INT41hベクタ登録
	xorw	%ax, %ax
	movw	%ax, %es
	movw	$keyboard_irq_handler, %ax
#	movw	$(41h_dummy := 0x41 * 4), %bx	# INT41hのIVTオフセット
	movw	$(0x41 * 4), %bx
#	movw	$(0x21 * 4), %bx
	cli
	movw	%ax, %es:(%bx)		# オフセット
	movw	%cs, %ax
	movw	%ax, %es:2(%bx)	# セグメント

	movw	$0x006c, %dx
	outb	%al, %dx	# 1μ秒ウェイト
	cmc
	cmc

	movw	$(0x0000 + 2), %dx
	inb	%dx, %al

	movb	$0, %al

#	movb	%al, _saveIMR_M

	movw	$0x006c, %dx
	outb	%al, %dx	# 1μ秒ウェイト
	cmc
	cmc

#	movb	$0b00100000, %dl
#	movb	$0b00001000, %dl
	movb	$0x02, %dl
	xorb	$0xff, %dl
	andb	%dl, %al
	movw	$(0x0000 + 2), %dx
	outb	%al, %dx	# 割り込み許可

	movw	$0x006c, %dx
	outb	%al, %dx	# 1μ秒ウェイト
	cmc
	cmc

	movw	$0x0604, %dx
	movb	$1, %al
	outb	%al, %dx	# キーボード割り込み許可

	sti

	ret


keyboard_irq_handler:
	pushw	%ax
	pushw	%bx
	pushw	%cx
	pushw	%dx
	pushw	%ds

	movw	%cs, %ax	# DS=CS (key_matrixアクセス用)
	movw	%ax, %ds

#	hlt

	movw	$0x0604, %dx
	inb	%dx, %al
	testb	$0x01, %al
	jz	end_handler

	movw	$0x0602, %dx	# ステータスレジスタ
	inb	%dx, %al
	testb	$0x01, %al	# OBF(データ有無)をチェック
	jz	end_handler

	# ポート0x600から1バイト目読む
	movw	$0x0600, %dx
	inb	%dx, %al

	movw	$key_firstbyte, %bx
	movb	(%bx), %ah

	testb	$0x80, %al	# bit7=0か？（有効データ）
	jz	normal0		# 入力

#	hlt

	movw	$key_firstbyte, %bx
	movb	%al, (%bx)

	movb	%al, %ah	# AH=1バイト目（フラグ保存）

	inb	%dx, %al	# AL=2バイト目（キーコード）

normal0:
	movb	%ah, %bl
	andb	$0xf0, %bl
	cmpb	$0xf0, %bl
	jz	make		# タイパマチックデータ

	cmpb	$0xe0, %bl
	jz	eoi		# デバイス属性情報か拡張データフォーマット

normal:
	# Make/Break判定
	testb	$0x10, %ah	# bit4=1ならBreak
	movb	$0, %ah
	jnz	break

make:
	movb	%al, %bl
	movb	$4, %cl
	shrb	%cl, %bl	# BL = 上位4bit

	# 2. 下位4ビットを抽出してビット位置にする
	andb	$0x0f, %al	# AL = 下位4bit
	xorb	%ah, %ah
	movw	%ax, %cx	# CLにシフト回数をセット

	movw	$1, %ax
	shlw	%cl, %ax

	# 3. 配列のアドレス計算 (word単位なので index * 2)
	xorb	%bh, %bh
	shlw	$1, %bx		# インデックスを2倍

	movw	$key_matrix, %cx
	addw	%cx, %bx

	orw	%ax, (%bx)	# ビットON（押下中）

	jmp	eoi

break:
	movb	%al, %bl
	movb	$4, %cl
	shrb	%cl, %bl	# BL = 上位4bit

	# 2. 下位4ビットを抽出してビット位置にする
	andb	$0x0f, %al	# AL = 下位4bit
	xorb	%ah, %ah
	movw	%ax, %cx	# CLにシフト回数をセット

	movw	$1, %ax
	shlw	%cl, %ax

	xorw	$0xffff, %ax

	# 3. 配列のアドレス計算 (word単位なので index * 2)
	xorb	%bh, %bh
	shlw	$1, %bx		# インデックスを2倍

	movw	$key_matrix, %cx
	addw	%cx, %bx

	andw	%ax, (%bx)	# ビットOFF

eoi:
#	movw	$0x006c, %dx
#	outb	%al, %dx	# 1μ秒ウェイト
#	cmc
#	cmc

end_handler:
#	movw	$0x0604, %dx
#	movb	$1, %al
#	outb	%al, %dx	# キーボード割り込み許可

#	movw	$0x006c, %dx
#	outb	%al, %dx	# 1μ秒ウェイト
#	cmc
#	cmc

#	movb	$0x20, %al
#	movw	$0x0010, %dx
#	outb	%al, %dx	# /* EOI(Slave) */

	movw	$0x006c, %dx
	outb	%al, %dx	# 1μ秒ウェイト
	cmc
	cmc

	movb	$0x20, %al
	movw	$0x0000, %dx
	outb	%al, %dx	# /* EOI(Master) */

	popw	%ds
	popw	%dx
	popw	%cx
	popw	%bx
	popw	%ax
	iret


	.section .data
	.align 2

key_matrix:
	.fill	128, 1, 0	# キーコード0-127のビットマップ（bit0=押下中）

key_firstbyte:
	.fill	1, 1, 0

INT_DATA_BLOCKS:
	.fill	NUM_INTS, 4, 0

INT_ENABLE_FLAGS:
	.long	0


	.section .bss
	.align 2
