.arch i8086
	.code16
	.text

	.global entry
entry:
	jmp	.Lentry_start

	/* ブートセクタのBPB（元の ORG 2 相当・先頭2バイトjmpの次から配置） */
	.byte	0x90
	.ascii	"HELLO98 "
	.word	1024
	.byte	1
	.word	4
	.byte	2
	.word	512
	.word	1232
	.byte	0xFE
	.word	4
	.word	16
	.word	2
	.long	0
	.long	0

.Lentry_start:
	cli

	movb	$0x0a, %ah
	movb	$0b00000000, %al
	int	$0x18

	movb	$0x0c, %ah
	int	$0x18

	movb	$0x16, %ah
	movb	$0xe1, %dh
	movb	$0x20, %dl
	int	$0x18

	/* テキストVRAM（文字面）セグメント A000h */
	movw	$0xa000, %ax
	movw	%ax, %es
	movb	$0x21, %es:0

	xorw	%ax, %ax
	movw	%ax, %ss
	movw	$0x7c00, %sp
	sti

	movw	%cs, %ax
	movw	%ax, %ds

	movw	$60, %si
	movw	$1024, %bx

	movw	$0x1000, %ax
	movw	%ax, %es
	movw	$0x0000, %bp

	movb	$0, %cl
	movb	$0, %dh
	movb	$2, %dl

	movb	$0x76, %ah
	movb	$0x90, %al
	movb	$0x03, %ch

.Lread_loop:
	pushw	%si
	pushw	%ax
	pushw	%bx
	pushw	%cx
	pushw	%dx
	int	$0x1b
	popw	%dx
	popw	%cx
	popw	%bx
	popw	%ax
	popw	%si

	jc	.Lread_error

	addw	%bx, %bp

	incb	%dl
	cmpb	$8, %dl
	jbe	.Lno_next_track

	movb	$1, %dl
	incb	%dh
	cmpb	$2, %dh
	jb	.Lno_next_track

	movb	$0, %dh
	incb	%cl

.Lno_next_track:
	decw	%si
	jnz	.Lread_loop

	movw	%cs, %ax
	movw	%ax, %ds
	movw	%ax, %es
	sti

	/* 1000:0000h へ遠方ジャンプ */
	.byte	0xea
	.word	0x0000, 0x1000

.Lread_error:
	movb	$0x17, %ah
	int	$0x18
1:
	jmp	1b

	.org	510
	.word	0xAA55

	/* 拡張BPB */
	.byte	0x29
	.long	0xFFFFFFFF
	.ascii	"NO NAME    "
	.ascii	"FAT12   "