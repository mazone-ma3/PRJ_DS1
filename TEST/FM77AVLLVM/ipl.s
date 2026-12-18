;====================================================================
; FM-7 Custom Boot Sector Loader (Track 0, Side 0, Sector 1)
; Load Address: $0100 (256 bytes max)
;====================================================================

        .EQU     DREAD,$FBFA ;FE08           ; Boot ROM Disk Read Entry
        .EQU     DEST,$300           ; 本体のロード先アドレス
        .EQU    SECTOR,256
        .EQU    SIZE,30000
        .EQU     SECTORS, (SIZE+SECTOR-1)/SECTOR  ; 読み込むセクタ数 (例: 16セクタ = 4KB)

;        .ORG     $0100

        .globl _start

_start:
START:
        ORCC    #$50            ; IRQ / FIRQ 割り込み禁止
        LDS     #$07FFF          ; スタックポインタを安全領域に設定

        lda #0x3b
        sta 0x0     ; break key cancel
        ldd #0x0
        std 0xfff6

        LDU  #0x7F00
        lda #1
        sta 0xfd13  ;サブモニタROMをAに

        CLRA
        TFR     A,DP            ; DP = $00 に初期化
;        SETDP   $00

        ; 起動時のブザーを短く鳴らす（動作確認用・不要なら削除可）
;        LDA     #$01
;        STA     $FD03

        lda     #24
        sta      PARAM
        ldx     #PARAM
        jsr     [DREAD]

        LDA     #$0A
        sta      PARAM

        LDX     #PARAM          ; DREAD用パラメータブロックをXに設定
        LDB     #SECTORS        ; 残り読み込みセクタ数カウンタ

        LDY     #DEST

LOAD_LOOP:
        STY     PARAM+2

        PSHS    B,Y             ; レジスタ退避
        JSR     [DREAD]           ; 1セクタ読み込み (エラー時はCarry=1)
        PULS    B,Y
        BCS     BOOT_ERR        ; 読み込みエラーなら停止

        PSHS    B

        ; 次のバッファアドレスへ (+$0100 = 256バイト)
        INC     2,X             ; バッファ上位バイトをインクリメント

        ; 次のセクタ番号へ (1?16の循環とトラック/サイド更新)
        LDA     5,X             ; 現在のセクタ番号 (1..16)
        INCA
        CMPA    #17
        BLO     SET_SEC

        LDA     #1              ; セクタを1に戻す
        INC     6,X             ; サイド番号をインクリメント (0 -> 1)
        LDB     6,X
        CMPB    #2
        BLO     SET_SEC

        CLR     6,X             ; サイドを0に戻す
        INC     4,X             ; トラック番号をインクリメント

SET_SEC:
        STA     5,X             ; 更新したセクタ番号を格納

        LEAY    SECTOR,Y

        PULS    B

        DECB
        BNE     LOAD_LOOP

        ; ロード完了：本体プログラムへジャンプ
        JMP     DEST

BOOT_ERR:
        ; エラー時は無限ループ（必要なら画面に 'E' 等を表示）
        BRA     BOOT_ERR

;--------------------------------------------------------------------
; DREAD ($FE08) パラメータブロック (7バイト)
;--------------------------------------------------------------------
PARAM:
        .BYTE     0               ; +0: コマンド番号 ($0A = DREAD)
        .BYTE     0
        .WORD     DEST            ; +2: 転送先メモリアドレス (Big Endian)
        .BYTE     0               ; +4: トラック番号 (0-39)
        .BYTE     2               ; +5: セクタ番号 (1-16) ※セクタ2から開始
        .BYTE     0               ; +6: サイド番号 (0 or 1)
        .BYTE     0               ; +7: ドライブ番号 (0-3)

;--------------------------------------------------------------------
; 256バイトパディング ($0100?$01FF)
;--------------------------------------------------------------------
;        FILL    $00, $0200-*
;        END     START
