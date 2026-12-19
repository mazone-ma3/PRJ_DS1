; crt0.s (llvm-mc / LLVM-Z80 向け)

;        .EXTERN __data_load
;        .EXTERN __data_start
;        .EXTERN __data_end
;        .EXTERN __bss_start
;        .EXTERN __bss_end
;        .EXTERN main

        .globl _start

_start:
INIT:   di                      ; 割り込み禁止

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
        jp       _main
