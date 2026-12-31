/* crt0.S - PC-88VA V3モード用 Cスタートアップ (0x1000:0x0000 配置・Tinyモデル) */
    .code16
    .section .text.startup, "ax"
    .global _start
    .extern main
    .extern __bss_start
    .extern __bss_end

_start:
    cli

//	movb	$0,%ah
//	movw	$'C',%dx
//	int		$0x83

//	hlt

    /* Tinyモデル: CS, DS, ES, SS をすべて 0x1000 に統一 */
    movw    %cs, %ax
    movw    %ax, %ds
    movw    %ax, %es
    movw    %ax, %ss

    /* スタックポインタをセグメント末尾 (0x1000:0xFFFE) に設定 */
    movw    $0xFFFE, %sp

    /* BSS領域 (__bss_start ～ __bss_end) をゼロクリア */
    movw    $__bss_start, %di
    movw    $__bss_end, %cx
    subw    %di, %cx            /* クリアするバイト数を計算 */
    jz      skip_bss            /* BSSが空ならスキップ */
    xorb    %al, %al
    cld
    rep     stosb               /* ES:DI に AL(0) を CX バイト書き込み */

skip_bss:
    sti

    /* C言語の main() 関数を呼び出し */
    call    main

    /* main() から戻ってきた場合は無限ループで停止 */
halt_loop:
    cli
    hlt
    jmp     halt_loop
