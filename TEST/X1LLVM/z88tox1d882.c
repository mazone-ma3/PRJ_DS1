#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define TRACKS 80
#define SECTORS_PER_TRK 16
#define SECTOR_SIZE 256
#define D88_HEADER_SIZE 0x2B0
#define DATA_START_SECTOR 0x0020  /* ロジカルセクタ32 (.d88オフセット 0x24C0) */
#define MAX_DATA_SECTORS (TRACKS * SECTORS_PER_TRK - DATA_START_SECTOR)

#pragma pack(push, 1)
typedef struct {
    char title[17];
    uint8_t reserved[9];
    uint8_t write_protect;
    uint8_t media_type;
    uint32_t disk_size;
    uint32_t track_offset[164];
} D88Header;

typedef struct {
    uint8_t c;
    uint8_t h;
    uint8_t r;
    uint8_t n;
    uint16_t num_sectors;
    uint8_t density;
    uint8_t deleted;
    uint8_t status;
    uint8_t reserved[5];
    uint16_t data_size;
} D88SectorHeader;

/* X1 IPL ROM ブートエントリ構造 (32バイト: Hu-BASIC互換) */
typedef struct {
    uint8_t  boot_flag;     /* 0x00: 0x01 (ブート有効) */
    char     title[13];     /* 0x01: タイトル (スペース埋め) */
    char     ext[3];        /* 0x0E: "Sys" */
    uint8_t  password;      /* 0x11: 0x20 (パスワードなし) */
    uint16_t load_size;     /* 0x12: 読み込みバイト数 */
    uint16_t load_addr;     /* 0x14: ロード先アドレス */
    uint16_t exec_addr;     /* 0x16: 実行開始アドレス */
    uint8_t  date[5];       /* 0x18: 日付 (0埋め) */
    uint8_t  start_sec_hi;  /* 0x1D: 開始セクタ上位 (0x00) */
    uint16_t start_sector;  /* 0x1E: 開始セクタ番号 (0x0020 = 32番セクタ) */
} X1BootEntry;
#pragma pack(pop)

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <input.bin> <output.d88> [org_addr_hex]\n", argv[0]);
        fprintf(stderr, "Example: %s game.bin game.d88 0100\n", argv[0]);
        return 1;
    }

    const char *in_path = argv[1];
    const char *out_path = argv[2];
    uint16_t org_addr = 0x0100;
    if (argc >= 4) {
        org_addr = (uint16_t)strtol(argv[3], NULL, 16);
    }

    /* 1. バイナリ読み込み */
    FILE *fin = fopen(in_path, "rb");
    if (!fin) {
        perror("fopen input.bin");
        return 1;
    }
    fseek(fin, 0, SEEK_END);
    long bin_size = ftell(fin);
    fseek(fin, 0, SEEK_SET);

    if (bin_size <= 0 || bin_size > 0xFE00) {
        fprintf(stderr, "Error: invalid binary size (%ld bytes).\n", bin_size);
        fclose(fin);
        return 1;
    }

    uint16_t total_sectors = (uint16_t)((bin_size + SECTOR_SIZE - 1) / SECTOR_SIZE);
    if (total_sectors > MAX_DATA_SECTORS) {
        fprintf(stderr, "Error: binary exceeds 2D disk capacity.\n");
        fclose(fin);
        return 1;
    }

    uint16_t aligned_bytes = total_sectors * SECTOR_SIZE;
    uint8_t *payload = (uint8_t *)calloc(1, aligned_bytes);
    if (!payload) {
        perror("calloc");
        fclose(fin);
        return 1;
    }
    fread(payload, 1, bin_size, fin);
    fclose(fin);

    /* 2. ブートセクタ (ロジカルセクタ 0 = Track 0, Sector 1) 作成 */
    uint8_t boot_sector[SECTOR_SIZE] = {0};
    X1BootEntry *be = (X1BootEntry *)boot_sector;
    be->boot_flag = 0x01;
    memcpy(be->title, "X1_APP       ", 13);
    memcpy(be->ext, "Sys", 3);
    be->password = 0x20;
    be->load_size = aligned_bytes;
    be->load_addr = org_addr;
    be->exec_addr = org_addr;
    be->start_sec_hi = 0x00;
    be->start_sector = DATA_START_SECTOR; /* 0x0020 -> .d88上の 0x24C0 */

    /* 3. D88 ヘッダ作成 */
    D88Header header;
    memset(&header, 0, sizeof(header));
    strncpy(header.title, "X1_BOOT_DISK", 16);
    header.media_type = 0x00; /* 2D */

    uint32_t track_bytes = (sizeof(D88SectorHeader) + SECTOR_SIZE) * SECTORS_PER_TRK;
    header.disk_size = D88_HEADER_SIZE + (track_bytes * TRACKS);
    for (int t = 0; t < TRACKS; t++) {
        header.track_offset[t] = D88_HEADER_SIZE + (track_bytes * t);
    }

    /* 4. .d88 出力 */
    FILE *fd88 = fopen(out_path, "wb");
    if (!fd88) {
        perror("fopen output.d88");
        free(payload);
        return 1;
    }

    fwrite(&header, sizeof(header), 1, fd88);

    uint8_t empty_sector[SECTOR_SIZE];
    memset(empty_sector, 0x00, sizeof(empty_sector));

    for (int t = 0; t < TRACKS; t++) {
        uint8_t c = t / 2;
        uint8_t h = t % 2;

        for (int s = 1; s <= SECTORS_PER_TRK; s++) {
            int lba = t * SECTORS_PER_TRK + (s - 1); /* 0..1279 の通しセクタ番号 */

            D88SectorHeader sh = {0};
            sh.c = c;
            sh.h = h;
            sh.r = s;
            sh.n = 1;
            sh.num_sectors = SECTORS_PER_TRK;
            sh.data_size = SECTOR_SIZE;

            fwrite(&sh, sizeof(sh), 1, fd88);

            if (lba == 0) {
                /* セクタ 0 (Track 0, Sector 1): ブートエントリ */
                fwrite(boot_sector, SECTOR_SIZE, 1, fd88);
            } else if (lba >= DATA_START_SECTOR && lba < DATA_START_SECTOR + total_sectors) {
                /* セクタ 32 (.d88 0x24C0) 以降: プログラム本体 */
                size_t idx = (size_t)(lba - DATA_START_SECTOR);
                fwrite(&payload[idx * SECTOR_SIZE], SECTOR_SIZE, 1, fd88);
            } else {
                fwrite(empty_sector, SECTOR_SIZE, 1, fd88);
            }
        }
    }

    fclose(fd88);
    free(payload);

    printf("Built %s: StartSector=0x%04X (D88 offset 0x24C0), Load/Exec=$%04X, Size=%uB\n",
           out_path, DATA_START_SECTOR, org_addr, aligned_bytes);
    return 0;
}
