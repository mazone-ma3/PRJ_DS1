/* link.ld */
MEMORY
{
    RAM (rwx) : ORIGIN = 0x0000, LENGTH = 64K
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

