/* boot.S - INT 1Bh で後続セクタをロードしてジャンプするブートセクタ (2HD 1024B/sec) */
    .code16
    .text
    .global _start

/* 定数定義 */
.set LOAD_SEG,      0x1000      /* ロード先セグメント (0x1000:0x0000) */
.set LOAD_OFF,      0x0000      /* ロード先オフセット */
.set READ_BYTES,    4096        /* 読み込みサイズ (1024B × 4セクタ) */
.set DA_UA_2HD0,    0x90        /* 1MB FDD (2HD) ユニット0 */

_start:
    /* 0x00: ジャンプ命令 + NOP */
    jmp     boot_entry
    nop

    /* 0x03: OEM名 & BPB (2HD 1.2MB 1024B/sector) */
    .ascii  "PC88VA  "
    .word   1024                /* バイト/セクタ */
    .byte   1                   /* セクタ/クラスタ */
    .word   1                   /* 予約セクタ数 */
    .byte   2                   /* FAT数 */
    .word   192                 /* ルートディレクトリエントリ数 */
    .word   1232                /* 総セクタ数 */
    .byte   0xFE                /* メディアディスクリプタ (2HD) */
    .word   2                   /* セクタ/FAT */
    .word   8                   /* セクタ/トラック */
    .word   2                   /* ヘッド数 */
    .word   0                   /* 隠しセクタ数 */

boot_entry:
    cli
    movw    %cs, %ax
    movw    %ax, %ds

    /* スタックを 0x4000:0x0000 に設定 */
    movw    $0x4000, %ax
    movw    %ax, %ss
    xorw    %sp, %sp
    sti

//	movb	$0,%ah
//	movw	$'A',%dx
//	int		$0x83

	movb	$0x00,%ah
	int		$0x80

	movb	$0x0a,%ah	/* mode set */
	movb	$0x23,%al	/* 1HD/2HD 1024Bytes */
	mov		$0x00,%ch
	int		$0x80

    movw    $LOAD_SEG, %ax
    movw    %ax, %es
    movw    $LOAD_OFF, %bp

	movb	$0x01,%ah
	movb	$0x23,%al	/* Sector nums */
	movb	$0x00,%ch	/* Logical drive no. */
	movb	$0x00,%cl	/* Logical Track no. */
	movb	$0x02,%dh	/* Start Sector */
	movb	$0x03,%dl	/* mfm & sector length */
	movb	$0x00,%bh	/* Cylinder */
	movb	$0x00,%bl	/* head */

	int		$0x80

	jnc	read_success

	add		$0x30,%ah
	mov		%ah,%dl
	mov		$0,%dh
	movb	$0,%ah

//	movw	$'B',%dx
	int		$0x83

	hlt

read_success:
    /* 本体プログラム側のデータセグメントをロード先に合わせる */
    movw    $LOAD_SEG, %ax
    movw    %ax, %ds
    movw    %ax, %es

    /* 0x1000:0x0000 へ FAR JMP して本体プログラムへ制御を移す */

//	movb	$0,%ah
//	movw	$'S',%dx
//	int		$0x83

	.byte	0xea
	.word	0x0000, 0x1000

    ljmp    $LOAD_SEG, $LOAD_OFF

boot_error:
    /* 読み込み失敗時は停止 */
    cli
halt_loop:
    hlt
    jmp     halt_loop

    /* セクタ末尾(1024バイト目)にブートシグネチャを配置 */
    .org    1022
    .word   0xAA55
