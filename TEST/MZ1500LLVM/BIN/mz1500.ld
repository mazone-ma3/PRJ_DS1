/* mz1500.ld */
ENTRY(_start)

MEMORY {
    RAM (rwx) : ORIGIN = 0x1200, LENGTH = 0xBE00 /* 0x1200 - 0xCFFF */
}

SECTIONS
{
    .text : { *(.text) *(.rodata) } > RAM
    
    /* .data セクションの設定 */
    .data : {
        __data_start = .;      /* RAM上の開始アドレス */
        *(.data)
        __data_end = .;        /* RAM上の終了アドレス */
	} > RAM

    /* BSSセクション */
    .bss : {
        __bss_start = .;
        *(.bss)
        *(COMMON)
        __bss_end = .;
    } > RAM
}
