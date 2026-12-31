# ==============================================================================
# PC-88VA V3モード 自作ブート＆カーネル 一括ビルド Makefile
# ==============================================================================

BIN = c:/winap/prefix-windows/bin

# ツールチェーン定義
HOST_CC     = gcc
IA16_CC     = $(BIN)/ia16-elf-gcc
IA16_AS     = $(BIN)/ia16-elf-as
IA16_LD     = $(BIN)/ia16-elf-ld
IA16_OBJCPY = $(BIN)/ia16-elf-objcopy
MKD88_TOOL  = mkd88
DISK_TITLE  = PC88VA_OS

# コンパイル・リンクフラグ
HOST_CFLAGS = -Wall -Os
IA16_CFLAGS =  -march=i8086 -ffreestanding -O2 -Wall -fno-builtin 
#-Wextra -mcmodel=tiny
IA16_ASFLAGS=  -mtune=i8086
#-mcmodel=tiny -ffreestanding
IA16_LDFLAGS= -T kernel.ld  -nostdlib

# ターゲットファイル名
TARGET_D88  = ds1_va.d88
BOOT_BIN    = boot.bin
KERNEL_BIN  = kernel.bin
WRITER_TOOL = write_d88.exe

# カーネルのソースファイル一覧（.c や .S を追加すれば自動ビルド）
KERNEL_SRCS = crt0.S ds1_va.c
KERNEL_OBJS = $(addsuffix .o, $(basename $(KERNEL_SRCS)))

# デフォルトターゲット: ビルドからD88書き込みまで実行
.PHONY: all init clean write

all: write

# 空の2HD D88イメージを新規生成するターゲット
init: $(MKD88_TOOL)
	./$(MKD88_TOOL) $(TARGET_D88) $(DISK_TITLE)

$(MKD88_TOOL): mkd88.c
	$(HOST_CC) $(HOST_CFLAGS) $< -o $@

# D88イメージへの書き込み
write: $(WRITER_TOOL) $(BOOT_BIN) $(KERNEL_BIN)
	@if [ ! -f "$(TARGET_D88)" ]; then \
		$(MAKE) init; \
	fi
	./$(WRITER_TOOL) $(TARGET_D88) $(BOOT_BIN) $(KERNEL_BIN)

# ホスト側D88書き込みツールのビルド
$(WRITER_TOOL): write_d88.c
	$(HOST_CC) $(HOST_CFLAGS) $< -o $@

# ブートセクタ (boot.bin) のビルド
$(BOOT_BIN): boot.o
	$(IA16_OBJCPY) -O binary $< $@

boot.o: boot.S
	$(IA16_CC) $(IA16_ASFLAGS) -c $< -o $@

# カーネル本体 (kernel.bin) のビルド
$(KERNEL_BIN): kernel.elf
	$(IA16_OBJCPY) -O binary $< $@

kernel.elf: $(KERNEL_OBJS) kernel.ld
	$(IA16_LD) $(IA16_LDFLAGS) $(KERNEL_OBJS) -o $@ -Map output.map

# カーネル用 Cソースのコンパイルルール
%.o: %.c
	$(IA16_CC) $(IA16_CFLAGS) -c $< -o $@

# カーネル用 アセンブリソースのコンパイルルール
%.o: %.s
	$(IA16_AS) $(IA16_ASFLAGS)  $< -o $@

# 生成物のクリーンアップ（target.d88 は削除しない）
clean:
	rm -f *.o *.elf $(BOOT_BIN) $(KERNEL_BIN) $(WRITER_TOOL) $(MKD88_TOOL)
