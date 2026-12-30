# --- 設定 ---
TARGET   = ds1_mz25

BINPATH=C:/WINAP/LLVM-Z80-23.1.7-r1-Windows-X64/bin/
BINPATH2=C:/WINAP/SDCC/bin/

CC       = $(BINPATH)clang
AS       = $(BINPATH)llvm-mc
LD       = $(BINPATH)ld.lld
OBJCOPY  = $(BINPATH)llvm-objcopy

# コンパイルオプション
CFLAGS   =  --target=z80 -Os

ASFLAGS  =  -filetype=obj -triple=z80

LIBPATH= C:/WINAP/LLVM-Z80-23.1.7-r1-Windows-X64/lib/z80/

# 中間ファイル
OBJS     = crt0.o $(TARGET).o

# --- ルール ---

all: $(TARGET).d88

# 1. パターンルール（.c から .o を作成）
%.o: %.c
#	$(CC) $(CFLAGS) $< -S -o $*.asm
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.s
	$(AS) $(ASFLAGS)  $< -o $@

# 2. ホストPC（gcc）用ビルドのルール
%.exe: %.c
	gcc $< -o $@

# 4. メインターゲット (D88ファイル生成)
$(TARGET).d88: $(OBJS) bin2d88_mz2500.exe
	$(LD) -T link.ld $(LIBPATH)z80_rt.a $(OBJS) -o $(TARGET).elf -Map=output.map
	$(OBJCOPY) -O binary $(TARGET).elf $(TARGET).bin
	bin2d88_mz2500 $(TARGET).bin $(TARGET).d88 8000 04 0000

# 依存関係
$(TARGET).o: $(TARGET).c inkey.h common.h ds1_pcg.h mode.h
crt0.o : crt0.s

clean:
	rm -f *.o *.d88 *.map *.bin *.elf
