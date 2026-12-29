; crt0.s
    .section .text.init
    .globl _start
_start:
    ld sp, 0xd000      ; スタックポインタをユーザーRAM末尾の直後に設定

        ; ==========================================
        ; 1. BSS セクションの 0 クリア (RAM)
        ; ==========================================
        ; ランタイムでサイズを計算: BC = __bss_end - __bss_start
        ld   hl, __bss_end
        ld   de, __bss_start
        xor  a                  ; キャリーフラグをクリア
        sbc  hl, de             ; HL = __bss_end - __bss_start (サイズ)
        ld   b, h
        ld   c, l               ; BC = サイズ

        ; サイズが 0 の場合はスキップ
        ld   a, b
        or   c
        jr   z, .bss_done

        ld   hl, __bss_start
        ld   de, __bss_start + 1
        ld   (hl), 0            ; 先頭を 0 にする

        dec  bc                 ; 最初の1バイト分を減らす
        ld   a, b
        or   c
        jr   z, .bss_done
        ldir                   ; 残りを 0 で埋める

.bss_done:
    call _main          ; C言語のmain関数へジャンプ
    jp 0x0000          ; 終了時はモニタROMへ戻る（必要に応じて halt 等に変更）
