.arch i8086
	.code16
	.text

	.section .text.startup, "ax", @progbits
	.global _start
_start:
	cli                     /* スタックやセグメント確立まで割り込みを一時停止 */

	/* ロード先セグメントに合わせて DS / ES / SS を揃える例
	   ※実際のロードセグメント（例: 0x0060 や 0x1000 等）に合わせて調整する */
	movw	%cs, %ax
	movw	%ax, %ds
	movw	%ax, %es
	movw	%ax, %ss

	/* スタックポインタを設定（スタックは上位から下位へ伸びるため余裕ある番地を指定） */
	movw	$0xFFFF, %sp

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
	sti                     /* 必要に応じて割り込みを再許可 */

	/* ここでサウンドドライバ初期化や main へ進む */
	callw	main_c

.Lhalt:
	hlt
	jmp	.Lhalt
