/* kernel.ld - 0x1000:0x0000 ロード用 リンカスクリプト */
OUTPUT_FORMAT("elf32-i386")
ENTRY(_start)

SECTIONS
{
    /* セグメント内オフセット 0x0000 から配置開始 */
    . = 0x0000;

    /* スタートアップルーチンを必ず先頭に配置 */
    .text : {
        *(.text.startup)
        *(.text*)
    }

    /* 読み取り専用データ（文字列リテラル・const変数など） */
    .rodata : ALIGN(2) {
        *(.rodata*)
    }

    /* 初期値ありグローバル・static変数 */
    .data : ALIGN(2) {
        *(.data*)
    }

    /* 初期値なしグローバル・static変数（実行時にcrt0.Sでゼロクリア） */
    .bss (NOLOAD) : ALIGN(2) {
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(2);
        __bss_end = .;
    }

    /* 不要なデバッグ・メタ情報を除外 */
    /DISCARD/ : {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }
}
