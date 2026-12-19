# --- 設定 ---
TARGET   = ds1_88

BINPATH=C:/WINAP/LLVM-Z80-23.1.6-r1-Windows-X64/bin/
BINPATH2=C:/WINAP/SDCC/bin/

CC       = $(BINPATH)clang
AS       = $(BINPATH)llvm-mc
LD       = $(BINPATH)ld.lld
OBJCOPY  = $(BINPATH)llvm-objcopy

# コンパイルオプション
CFLAGS   =  --target=z80 -Os -c

ASFLAGS  =  -filetype=obj -triple=z80

LIBPATH= C:/WINAP/LLVM-Z80-23.1.5-r1-Windows-X64/lib/z80/

# 中間ファイル
OBJS     = crt0.o $(TARGET).o

# --- ルール ---

all: $(TARGET).d88

# 1. パターンルール（.c から .o を作成）
%.o: %.c
	$(CC) $(CFLAGS) $< -o $@

%.o: %.s
	$(AS) $(ASFLAGS)  $< -o $@

# 2. ホストPC（gcc）用ビルドのルール
%.exe: %.c
	gcc $< -o $@

# 3.fast ipl.bin の生成ルール
fastipl.bin: fastipl.s
	$(AS) $(ASFLAGS) $< -o fastipl.o
	$(LD)  --image-base=0 -Ttext=0xc000 -o fastipl.elf fastipl.o
	$(OBJCOPY) -I elf -O binary fastipl.elf $@

# 4. メインターゲット (D88ファイル生成)
$(TARGET).d88: $(OBJS) fastipl.bin make_2d.exe
	$(LD) -T link.ld $(LIBPATH)z80_rt.a $(OBJS) -o $(TARGET).elf -Map=output.map
	$(OBJCOPY) -O binary $(TARGET).elf $(TARGET).bin
	make_2d.exe fastipl.bin $(TARGET).bin $(TARGET).d88

# 依存関係
$(TARGET).o: $(TARGET).c inkey.h common.h ds1_88.h font88.h mode.h
crt0.o : crt0.s

clean:
	rm -f *.o *.d88 *.map *.bin *.elf
