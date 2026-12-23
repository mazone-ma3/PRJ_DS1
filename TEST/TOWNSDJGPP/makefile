# DS1.EXP makefile for FM TOWNS GCC (GCCクロスコンパイル開発環境)

# --- 設定 ---
TARGET       = ds1_twg
GCCROOT      = c:\winap\djgpp12.2.0
GCCROOT2     = C:\tgcc

BIN          = $(GCCROOT)\bin
BIN2         = $(GCCROOT2)\bin
LIB_PATH     = $(GCCROOT2)\lib
INC_PATH     = $(GCCROOT2)\include

# ツール定義
#CC           = $(BIN2)\gcc
CC           = $(BIN)\i586-pc-msdosdjgpp-gcc
AS           = $(BIN2)\as
LD           = $(BIN2)\ld_towns
GENEXP       = $(BIN2)\genexp3

# フラグ定義
CCFLAGS      = -O1 -msoft-float -Ic:/tgcc/include -S

LDFLAGS      = -N -S -L$(LIB_PATH) -lTN -lce -lme -lpc -lt

# 中間ファイル
OBJS         = $(TARGET).o

CRT0         = $(LIB_PATH)\crt0.o

# --- ルール ---

all: $(TARGET).EXP

# 1. パターンルール（.c -> .o）
# 中間ファイル .i や .s を自動で処理する流れを定義
%.o: %.c
	$(CC) $< $(CCFLAGS) -o $*.asm
	sed -i 's/\t\.section\s\+//' $*.asm
	sed -i 's/\.lcomm \([^,]*\),\([^,]*\),[0-9]*/\.lcomm \1, \2/' $*.asm
	$(AS)  -o $*.o $*.asm
#	@rm -f $*.asm

# 2. パターンルール（.s -> .o）
%.o: %.s
	$(AS) -o $@ $<

# 3. リンク（.bin生成）
$(TARGET).bin: $(OBJS)
	$(LD) -N -o $@  $(CRT0) $(OBJS) $(LDFLAGS)
# -Map=map

# 4. EXPファイル変換
$(TARGET).EXP: $(TARGET).bin
	$(GENEXP) $< $@

# --- 依存関係 ---
$(TARGET).o: $(TARGET).c common.h inkey.h

clean:
	rm -f *.o *.bin *.EXP
