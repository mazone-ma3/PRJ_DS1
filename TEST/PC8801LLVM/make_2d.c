#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define TRACKS 80
#define SECTORS_PER_TRK 16
#define SECTOR_SIZE 256
#define D88_HEADER_SIZE 0x2B0
#define MAX_PAYLOAD_SECTORS (TRACKS * SECTORS_PER_TRK - 1)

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
#pragma pack(pop)

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <ipl.bin> <main.bin> <output.d88>\n", argv[0]);
        return 1;
    }

    const char *ipl_path = argv[1];
    const char *main_path = argv[2];
    const char *out_path = argv[3];

    /* 1. IPL バイナリ読み込み (最大254バイト: 末尾2バイトはセクタ数格納用) */
    uint8_t sec1[SECTOR_SIZE] = {0};
    FILE *fipl = fopen(ipl_path, "rb");
    if (!fipl) {
        perror("fopen ipl.bin");
        return 1;
    }
    fseek(fipl, 0, SEEK_END);
    long ipl_size = ftell(fipl);
    fseek(fipl, 0, SEEK_SET);

    if (ipl_size <= 0 || ipl_size > 254) {
        fprintf(stderr, "Error: ipl.bin must be 1..254 bytes (actual: %ld bytes).\n", ipl_size);
        fclose(fipl);
        return 1;
    }
    fread(sec1, 1, ipl_size, fipl);
    fclose(fipl);

    /* 2. 2次ロードバイナリ (main.bin) 読み込み */
    FILE *fmain = fopen(main_path, "rb");
    if (!fmain) {
        perror("fopen main.bin");
        return 1;
    }
    fseek(fmain, 0, SEEK_END);
    long main_size = ftell(fmain);
    fseek(fmain, 0, SEEK_SET);

    if (main_size <= 0) {
        fprintf(stderr, "Error: main.bin is empty.\n");
        fclose(fmain);
        return 1;
    }

    uint16_t total_sectors = (uint16_t)((main_size + SECTOR_SIZE - 1) / SECTOR_SIZE);
    if (total_sectors > MAX_PAYLOAD_SECTORS) {
        fprintf(stderr, "Error: main.bin too large (%ld bytes).\n", main_size);
        fclose(fmain);
        return 1;
    }

    /* セクタ1の末尾2バイト ($C0FE-$C0FF) に総セクタ数をリトルエンディアンで格納 */
    sec1[0xFE] = total_sectors & 0xFF;
    sec1[0xFF] = (total_sectors >> 8) & 0xFF;

    size_t padded_size = (size_t)total_sectors * SECTOR_SIZE;
    uint8_t *payload = (uint8_t *)calloc(1, padded_size);
    if (!payload) {
        perror("calloc");
        fclose(fmain);
        return 1;
    }
    fread(payload, 1, main_size, fmain);
    fclose(fmain);

    /* 3. D88 ヘッダ作成 */
    D88Header header;
    memset(&header, 0, sizeof(header));
    strncpy(header.title, "PC88_DISK", 16);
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
    memset(empty_sector, 0xE5, sizeof(empty_sector));

    size_t payload_idx = 0;

    for (int t = 0; t < TRACKS; t++) {
        uint8_t c = t / 2;
        uint8_t h = t % 2;

        for (int s = 1; s <= SECTORS_PER_TRK; s++) {
            D88SectorHeader sh = {0};
            sh.c = c;
            sh.h = h;
            sh.r = s;
            sh.n = 1;
            sh.num_sectors = SECTORS_PER_TRK;
            sh.data_size = SECTOR_SIZE;

            fwrite(&sh, sizeof(sh), 1, fd88);

            if (c == 0 && h == 0 && s == 1) {
                fwrite(sec1, SECTOR_SIZE, 1, fd88);
            } else if (payload_idx < total_sectors) {
                fwrite(&payload[payload_idx * SECTOR_SIZE], SECTOR_SIZE, 1, fd88);
                payload_idx++;
            } else {
                fwrite(empty_sector, SECTOR_SIZE, 1, fd88);
            }
        }
    }

    fclose(fd88);
    free(payload);

    printf("Built %s: IPL=%ldB, Main=%ldB (%u sectors)\n",
           out_path, ipl_size, main_size, total_sectors);
    return 0;
}
