; ==============================================================================
; PC-8801 2D 高速IPL (トラック一括READ + コマンド0x12 2バイト高速転送 修正版)
; ==============================================================================

           .EQU     LOAD_ADDR,0x0000       ; 2次バイナリのロード＆実行先アドレス
           .EQU     SECTOR_CNT,0xC0FE       ; mkd88 がセクタ総数を書き込む固定アドレス

;            ORG     0xC000

            .global _start

_start:
START:
            DI
            LD      SP, 0xC000

            ; --- メモリマップ初期化 ---
            LD      A, (0xE6C2)
            OR      0x02             ; Bit 1 = 1 (0x0000-0x7FFF をメインRAM化)
            LD      (0xE6C2), A
            OUT     (0x31), A

            LD      A, 0xF0          ; テキストウィンドウ (0x8000-0x83FF) を 0xF000 へ退避
            OUT     (0x70), A

            ; --- 8255 ポートC 初期化 (ATN=0, DAC=0, RFD=0, DAV=0) ---
            LD      A, 0x0E
            OUT     (0xFF), A
            LD      A, 0x0C
            OUT     (0xFF), A
            LD      A, 0x0A
            OUT     (0xFF), A
            LD      A, 0x08
            OUT     (0xFF), A

            ; --- サブシステムを両面 (2D) モードに設定 ---
            LD      A, 0x17          ; コマンド 0x17: セットサーフィスモード
            CALL    PUTCOM
            LD      A, 0x0F          ; 全ドライブ両面モード
            CALL    PUTDAT

            ; --- ロードループ準備 ---
            LD      HL, LOAD_ADDR   ; 転送先アドレス
            LD      BC, (SECTOR_CNT); 残り総セクタ数 (1..1279)
            LD      D, 0            ; 現在のトラック番号 (0..79)
            LD      E, 2            ; 開始セクタ番号 (トラック0はセクタ2から)

TRACK_LOOP:
            ; このトラックで読み込むセクタ数 (A) を計算 (17 - E)
            LD      A, 17
            SUB     E

            ; 残り総セクタ数 (BC) が A 未満なら C に制限
            INC     B
            DEC     B
            JR      NZ, DO_READ
            CP      C
            JR      C, DO_READ
            LD      A, C

DO_READ:
            PUSH    BC              ; 残り総セクタ数退避
            PUSH    DE              ; D=トラック, E=開始セクタ退避
            PUSH    AF              ; A=今回読むセクタ数退避

            ; コマンド 0x02: READ DATA (1トラック分一括読み込み)
            LD      B, A            ; B = セクタ数
            LD      A, 0x02
            CALL    PUTCOM
            LD      A, B            ; セクタ数 (1..16)
            CALL    PUTDAT
            XOR     A               ; ドライブ 0
            CALL    PUTDAT
            LD      A, D            ; トラック番号
            CALL    PUTDAT
            LD      A, E            ; 開始セクタ番号
            CALL    PUTDAT

            ; コマンド 0x12: FAST SEND DATA (高速2バイト転送)
            LD      A, 0x12
            CALL    PUTCOM

FAST_SEC_LOOP:
            PUSH    BC              ; 外側セクタカウンタ退避
            LD      B, 128          ; 128ペア = 256バイト

FAST_PAIR_LOOP:
            ; ★重要: 2バイト(1ペア)ごとに RFD = 1 を立てて次のペアを要求する
            LD      A, 0x0B          ; RFD = 1
            OUT     (0xFF), A

            ; 1バイト目待ち (DAV == 1)
WAIT_DAV_HI:
            IN      A, (0xFE)
            AND     0x01
            JR      Z, WAIT_DAV_HI

            LD      A, 0x0A          ; RFD = 0
            OUT     (0xFF), A

            IN      A, (0xFC)        ; 1バイト目取得
            LD      (HL), A
            INC     HL

            LD      A, 0x0D          ; DAC = 1
            OUT     (0xFF), A

            ; 2バイト目待ち (DAV == 0)
WAIT_DAV_LO:
            IN      A, (0xFE)
            AND     0x01
            JR      NZ, WAIT_DAV_LO

            IN      A, (0xFC)        ; 2バイト目取得
            LD      (HL), A
            INC     HL

            LD      A, 0x0C          ; DAC = 0
            OUT     (0xFF), A

            DJNZ    FAST_PAIR_LOOP

            POP     BC              ; 外側セクタカウンタ復帰
            DJNZ    FAST_SEC_LOOP

            ; --- 残りセクタ数とトラック番号の更新 ---
            POP     AF              ; A = 今回読んだセクタ数
            POP     DE              ; D = 現在のトラック番号
            POP     BC              ; BC = 残り総セクタ数

            ; BC = BC - A
            LD      E, A
            LD      A, C
            SUB     E
            LD      C, A
            JR      NC, NO_BORROW
            DEC     B
NO_BORROW:
            ; 次のトラック準備 (トラック番号 +1, 開始セクタは常に 1)
            INC     D
            LD      E, 1

            ; BC != 0 なら次のトラックへ
            LD      A, B
            OR      C
            JR      NZ, TRACK_LOOP

            ; 全セクタロード完了 -> 実行開始
            JP      LOAD_ADDR

; ------------------------------------------------------------------------------
; サブシステム通信ルーチン (コマンド/パラメータ送信用)
; ------------------------------------------------------------------------------
PUTCOM:
            PUSH    AF
            LD      A, 0x0F          ; ATN = 1
            OUT     (0xFF), A
            JR      PUTDAT_BODY

PUTDAT:
            PUSH    AF
PUTDAT_BODY:
            IN      A, (0xFE)
            AND     0x02             ; RFD == 1 待ち
            JR      Z, PUTDAT_BODY

            LD      A, 0x0E          ; ATN = 0
            OUT     (0xFF), A

            POP     AF
            OUT     (0xFD), A        ; データ出力

            LD      A, 0x09          ; DAV = 1
            OUT     (0xFF), A
WAIT_DAC1:
            IN      A, (0xFE)
            AND     0x04             ; DAC == 1 待ち
            JR      Z, WAIT_DAC1

            LD      A, 0x08          ; DAV = 0
            OUT     (0xFF), A
WAIT_DAC0:
            IN      A, (0xFE)
            AND     0x04             ; DAC == 0 待ち
            JR      NZ, WAIT_DAC0
            RET
