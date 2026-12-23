# --- 設定 ---
BIN = c:/winap/prefix-windows/bin
SRC = .
BUILD = BIN
LDDIR = .

PREFIX    ?= ia16-elf-
CC         = $(BIN)/$(PREFIX)gcc
AS         = $(BIN)/$(PREFIX)as
LD         = $(BIN)/$(PREFIX)ld
OBJCOPY    = $(BIN)/$(PREFIX)objcopy

# コンパイル・アセンブラフラグ（環境に合わせて調整）
CFLAGS     = -Os -march=i80186 -ffreestanding -fno-builtin -Wall
ASFLAGS    = -mtune=i8086

# 出力ファイル
IPL_ELF    = $(BUILD)/townsipl.elf
IPL_BIN    = $(BUILD)/townsipl.bin
APP_ELF    = $(BUILD)/app.elf
APP_BIN    = $(BUILD)/app.bin
DISK_IMG   = $(BUILD)/ds1_tw16.xdf

# ソースファイル
IPL_SRC    = $(SRC)/townsipl.s
APP_C_SRCS = $(SRC)/ds1_tw16.c
# $(SRC)/sound_logic.c
APP_S_SRCS = $(SRC)/start.s
# $(SRC)/sound_drv.s

APP_OBJS   = $(patsubst $(SRC)/%.s,$(BUILD)/%.o,$(APP_S_SRCS)) \
             $(patsubst $(SRC)/%.c,$(BUILD)/%.o,$(APP_C_SRCS))

.PHONY: all clean dirs

all: $(DISK_IMG)

dirs:
	mkdir -p $(BUILD)

# --- 1. IPL（先頭セクタ用ローダ） ---
$(IPL_ELF): $(IPL_SRC) $(LDDIR)/ipl.ld | dirs
	$(AS) $(ASFLAGS) $< -o $(BUILD)/ipl.o
	$(LD) -T $(LDDIR)/ipl.ld -nostdlib $(BUILD)/ipl.o -o $@

$(IPL_BIN): $(IPL_ELF)
	$(OBJCOPY) -O binary $< $@

# --- 2. 本体（Cスタートアップ + ゲーム + サウンドドライバ） ---
$(BUILD)/%.o: $(SRC)/%.c | dirs
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: $(SRC)/%.s | dirs
	$(AS) $(ASFLAGS) $< -o $@

$(APP_ELF): $(APP_OBJS) $(LDDIR)/app.ld
	$(LD) -T $(LDDIR)/app.ld -nostdlib $(APP_OBJS) -o $@ -Map=output.map

$(APP_BIN): $(APP_ELF)
	$(OBJCOPY) -O binary $< $@

# --- 3. ディスクイメージ生成（IPL + パディング + 本体） ---
# 例: IPLを 1024B（PC-9801 2HDの1セクタサイズ等、実際の環境に合わせて変更）に揃えて結合
$(DISK_IMG): $(IPL_BIN) $(APP_BIN)
	dd if=/dev/zero of=$@ bs=1024 count=1232 2>/dev/null
	dd if=$(IPL_BIN) of=$@ conv=notrunc 2>/dev/null
	dd if=$(APP_BIN) of=$@ seek=1 bs=1024 conv=notrunc 2>/dev/null

clean:
	rm -rf $(BUILD)