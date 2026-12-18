OUTPUT_FORMAT("elf32-i386") /* 環境の ia16-ld が対応するターゲット形式に合わせる */
ENTRY(_start)

SECTIONS
{
    /* IPL / ロード先基準（例: 0x0000 基準でオフセット配置する場合） */
    . = 0x0000;

    .text : {
        *(.text.startup)
        *(.text .text.*)
    }

    .rodata : {
        . = ALIGN(2);
        *(.rodata .rodata.*)
    }

    /* サウンドドライバやデータを別セクションに分けてまとめる例 */
    .sound : {
        . = ALIGN(16); /* セグメント境界（パラグラフ単位）に揃えると扱いやすい */
        __sound_start = .;
        *(.sound .sound.*)
        __sound_end = .;
    }

    .data : {
        . = ALIGN(2);
        __data_start = .;
        *(.data .data.*)
        __data_end = .;
    }

    /* 未初期化領域（バイナリファイル上はNOLOADにすると余計なゼロ埋めを避けやすい） */
    .bss (NOLOAD) : {
        . = ALIGN(2);
        __bss_start = .;
        *(.bss .bss.*)
        *(COMMON)
        __bss_end = .;
    }

    /DISCARD/ : {
        *(.eh_frame)
        *(.comment)
        *(.note*)
    }
}