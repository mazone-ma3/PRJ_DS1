	.code16
	.arch i186

	.section .text
	.align 1

	.globl _start
_start:
	# offset 0x0000: IPL4 magic
	.ascii "IPL4"

	# offset 0x0004: short jmp + nop (matches original org 0004h)
	.org 0x0004
	jmp	start
	nop

	# offset 0x000b: BPB
	.org 0x000b
	.word	1024
	.byte	1
	.word	1
	.byte	2
	.word	0x00c0
	.word	0x04d0
	.byte	0xfe
	.word	2
	.word	8
	.word	2
	.long	0
//	.long	0

	# offset 0x0020: IO.SYS parameters
	.org 0x0020
io_sys_lba:
	.long	0x00000001
io_sys_secs:
	.long	0x00000040

	# offset 0x005e: entry point
	.org 0x005e
start:
	cmpb	$2, %bl		# BOOTDEV_FD
	je	boot
	lret

boot:
	cli
	movw	%cs, %ax
	movw	%ax, %ds
	movw	%ax, %es
	movw	%ax, %ss
	movw	$0xb000, %sp	# ロード領域の下にスタック
	sti

#	jmp	read
	jmp	grp

	movw	$0xfda0, %dx
	xorb	%al, %al
	outb	%al, %dx

	movw	$crtcinitdata, %si
	movw	$32, %cx

loops:
	movb	$32, %al
	subb	%cl, %al
	movw	$0x0440, %dx
	outb	%al, %dx
	movw	(%si), %ax
	addw	$2, %dx
	outw	%ax, %dx
	addw	$2, %si
	loop	loops

	movw	$0x0448, %dx
	xorb	%al, %al
	outb	%al, %dx
	addw	$2, %dx
	movb	$0x15, %al
	outb	%al, %dx

	movw	$0x0448, %dx
	movb	$1, %al
	outb	%al, %dx
	addw	$2, %dx
	movb	$0x09, %al
	outb	%al, %dx

	movw	$0xfda0, %dx
	movb	$8, %al
	outb	%al, %dx

#	movw	$0xffa0, %dx
#	movb	$0, %al
#	outb	%al, %dx

grp:
	# 画面FILL (VRAM C0000h - を青で塗りつぶし)
	movb	$0x00, %al	# VRAM
	movw	$0x0404, %dx
	outb	%al, %dx

	movw	$0xc000, %ax
	movw	%ax, %es

	movb	$0x67, %al	# all plane display
	movw	$0xff82, %bx
	movb	%al, %es:(%bx)

	movb	$0x0f, %al	# All plane write
	movw	$0xff81, %bx
	movb	%al, %es:(%bx)

	movb	$0x00, %al	# vram page 0 write
	movw	$0xff83, %bx
	movb	%al, %es:(%bx)

loop2:
	xorw	%di, %di
	movw	$0x4000, %cx	# 16K words = 32KB
	movw	$0x0000, %ax
#	movw	$0xff1f, %ax
	rep stosw

#	jmp	loop2

read:
	# FAR CALLでディスク読み込み (0xFFFB:0x0014)
	movw	$0x1000, %ax	# 本体ロード先セグメント
	movw	%ax, %ds
	xorw	%di, %di	# オフセット0

	movb	$0x20, %al	# 読み込み関数（リバース準拠の仮値）

	movw	$0, %cx		# Cylinder
	movb	$0, %dh		# Head
	movb	$2, %dl		# Sector

	movw	$60, %si

read_loop:
	pushw	%ax
	pushw	%bx
	pushw	%cx
	pushw	%dx
	pushw	%si
	pushw	%di

	movb	$5, %ah		# READ SECTOR
	movw	$1, %bx		# NUMBER OF SECTORS

	lcall	$0xfffb, $0x0014

	testb	%ah, %ah
	jne	load_error

	popw	%di
	popw	%si
	popw	%dx
	popw	%cx
	popw	%bx
	popw	%ax

	addw	$1024, %di

	incb	%dl
	cmpb	$8, %dl		# Sector 8
	jbe	no_next_track

	movb	$1, %dl
	incb	%dh		# Head Change
	cmpb	$2, %dh
	jb	no_next_track

	movb	$0, %dh
	incw	%cx		# Cylinder

no_next_track:
	decw	%si		# 残りセクタ数 -1
	jnz	read_loop	# 0になるまでループ

	# 本体へジャンプ（1000:0000）
#	ljmp	$0x1000, $0x0000
	.byte	0x0ea
	.word	0x0000
	.word	0x1000

load_error:

	# エラー時FILL
	pushw	%cx
	pushw	%dx

	movw	$0xc000, %ax
	movw	%ax, %es

	movb	$0x02, %al	# C1 plane write
	movw	$0xff81, %bx
	movb	%al, %es:(%bx)

	xorw	%di, %di
	movw	$0x4000, %cx
	movw	$0xffff, %ax
	rep stosw

	popw	%dx
	popw	%cx

	movw	$0xe000, %ax
	movw	%ax, %es
	cli
	hlt

crtcinitdata:
	.word	0x0040, 0x0320, 0x0000, 0x0000, 0x035f, 0x0000, 0x0010, 0x0000
	.word	0x036f, 0x009c, 0x031c, 0x009c, 0x031c, 0x0040, 0x0360, 0x0040
	.word	0x0360, 0x0000, 0x009c, 0x0000, 0x0050, 0x0000, 0x009c, 0x0000
	.word	0x0080, 0x004a, 0x0001, 0x0000, 0x801f, 0x0003, 0x0000, 0x0150
