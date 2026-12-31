#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

/* 2HD (1.2MB) ディスクジオメトリ定数 */
#define NUM_CYLINDERS     77
#define NUM_HEADS         2
#define TOTAL_TRACKS      (NUM_CYLINDERS * NUM_HEADS) /* 154 トラック */
#define SECTORS_PER_TRACK 8
#define SECTOR_SIZE_CODE  3     /* 0:128, 1:256, 2:512, 3:1024 */
#define SECTOR_BYTES      1024
#define FILL_BYTE         0xE5  /* フロッピーフォーマット時の標準パディング値 */

#pragma pack(push, 1)
/* D88 ディスクヘッダ (688バイト / 0x2B0) */
typedef struct {
    char     title[17];         /* ディスク名 (16文字 + NUL) */
    uint8_t  reserved[9];       /* 予約領域 */
    uint8_t  write_protect;     /* ライトプロテクト (0x00:なし, 0x10:あり) */
    uint8_t  media_flag;        /* メディアタイプ (0x20: 2HD) */
    uint32_t disk_size;         /* ディスク全体のバイトサイズ */
    uint32_t track_offset[164]; /* 各トラックへのオフセットテーブル */
} D88Header;

/* D88 セクタヘッダ (16バイト / 0x10) */
typedef struct {
    uint8_t  c;                 /* シリンダ番号 (C: 0..76) */
    uint8_t  h;                 /* ヘッド番号 (H: 0..1) */
    uint8_t  r;                 /* セクタ番号 (R: 1..8) */
    uint8_t  n;                 /* セクタサイズコード (3 = 1024B) */
    uint16_t num_sectors;       /* トラック内セクタ数 (8) */
    uint8_t  density;           /* 記録密度 (0x00: MFM倍密度) */
    uint8_t  deleted;           /* 削除マーク (0x00: 正常) */
    uint8_t  status;            /* FDCステータス (0x00: 正常) */
    uint8_t  reserved[5];       /* 予約領域 */
    uint16_t data_size;         /* データ部サイズ (1024) */
} D88SectorHeader;
#pragma pack(pop)

int main(int argc, char *argv[]) {
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "Usage: %s <output.d88> [disk_title]\n", argv[0]);
        return 1;
    }

    const char *out_path = argv[1];
    const char *title    = (argc == 3) ? argv[2] : "PC88VA_BOOT";

    D88Header header;
    memset(&header, 0, sizeof(D88Header));

    /* ディスクタイトルのコピー（最大16文字） */
    strncpy(header.title, title, 16);
    header.title[16] = '\0';

    header.write_protect = 0x00; /* 書き込み許可 */
    header.media_flag    = 0x20; /* 2HD (1.2MB) */

    /* 1トラックあたりのファイル内バイト数 = (16 + 1024) * 8 = 8320 バイト */
    const uint32_t track_bytes = (sizeof(D88SectorHeader) + SECTOR_BYTES) * SECTORS_PER_TRACK;
    uint32_t current_offset = sizeof(D88Header); /* 0x2B0 (688) から開始 */

    for (int trk = 0; trk < TOTAL_TRACKS; trk++) {
        header.track_offset[trk] = current_offset;
        current_offset += track_bytes;
    }
    header.disk_size = current_offset; /* 総ファイルサイズ: 1,281,968 バイト */

    FILE *fp = fopen(out_path, "wb");
    if (!fp) {
        perror("Failed to create D88 file");
        return 1;
    }

    /* 1. ディスクヘッダの書き込み */
    if (fwrite(&header, sizeof(D88Header), 1, fp) != 1) {
        perror("Failed to write D88 header");
        fclose(fp);
        return 1;
    }

    /* セクタデータ用の 0xE5 充填バッファ */
    uint8_t sector_data[SECTOR_BYTES];
    memset(sector_data, FILL_BYTE, SECTOR_BYTES);

    /* 2. 全トラック・全セクタの書き込み */
    for (int c = 0; c < NUM_CYLINDERS; c++) {
        for (int h = 0; h < NUM_HEADS; h++) {
            for (int r = 1; r <= SECTORS_PER_TRACK; r++) {
                D88SectorHeader sec_hdr;
                memset(&sec_hdr, 0, sizeof(D88SectorHeader));

                sec_hdr.c           = (uint8_t)c;
                sec_hdr.h           = (uint8_t)h;
                sec_hdr.r           = (uint8_t)r;
                sec_hdr.n           = SECTOR_SIZE_CODE;
                sec_hdr.num_sectors = SECTORS_PER_TRACK;
                sec_hdr.density     = 0x00; /* MFM倍密度 */
                sec_hdr.deleted     = 0x00;
                sec_hdr.status      = 0x00;
                sec_hdr.data_size   = SECTOR_BYTES;

                if (fwrite(&sec_hdr, sizeof(D88SectorHeader), 1, fp) != 1 ||
                    fwrite(sector_data, 1, SECTOR_BYTES, fp) != SECTOR_BYTES) {
                    perror("Failed to write sector data");
                    fclose(fp);
                    return 1;
                }
            }
        }
    }

    fclose(fp);
    printf("Created blank 2HD D88 image: %s (%u bytes, Title: \"%s\")\n",
           out_path, header.disk_size, header.title);
    return 0;
}
