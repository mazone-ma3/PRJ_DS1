# ターゲット設定
TARGET   = ds1mz
PROGNAME = ds1mz
LOADADDR = 1200

BINPATH=C:/WINAP/LLVM-Z80-23.1.7-r1-Windows-X64/bin

# ツールチェイン設定（必要に応じてパスを調整）
HOST_CC  = gcc
Z80_CC   = $(BINPATH)/clang
LD       = $(BINPATH)/ld.lld
OBJCOPY  = $(BINPATH)/llvm-objcopy

# コンパイル・リンクオプション
HOST_CFLAGS = -O2 -Wall
Z80_CFLAGS  = --target=z80-unknown-none-elf -Os -Wall -ffreestanding -nostdlib
LDFLAGS     = -Wl,-T,mz1500.ld
LIBPATH= C:/WINAP/LLVM-Z80-23.1.7-r1-Windows-X64/lib/z80

# ファイル一覧
Z80_SRCS = crt0.s $(TARGET).c
TOOL_SRC = bin2mzt.c
TOOL_BIN = bin2mzt.exe

.PHONY: all clean

all: $(TARGET).mzt

# 1. ホスト側変換ツールのビルド
$(TOOL_BIN): $(TOOL_SRC)
	$(HOST_CC) $(HOST_CFLAGS) $(TOOL_SRC) -o $(TOOL_BIN)

# 2. Z80 ELFバイナリの生成
$(TARGET).elf: $(Z80_SRCS) mz1500.ld
	$(Z80_CC) $(Z80_CFLAGS) $(LDFLAGS) $(Z80_SRCS) $(LIBPATH)/z80_rt.a -o $@

# 3. 生バイナリの抽出
$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

# 4. .mztファイルの生成
$(TARGET).mzt: $(TARGET).bin $(TOOL_BIN)
	./$(TOOL_BIN) $< $@ $(PROGNAME) $(LOADADDR) $(LOADADDR)

clean:
	rm -f $(TARGET).elf $(TARGET).bin $(TARGET).mzt $(TOOL_BIN)