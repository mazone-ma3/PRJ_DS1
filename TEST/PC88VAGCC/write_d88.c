#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#pragma pack(push, 1)
/* D88 ディスクヘッダ (688バイト / 0x2B0) */
typedef struct {
    char     title[17];         /* ディスク名 (16文字 + NUL) */
    uint8_t  reserved[9];       /* 予約領域 */
    uint8_t  write_protect;     /* ライトプロテクト (0x00:なし, 0x10:あり) */
    uint8_t  media_flag;        /* メディアタイプ (0x00:2D, 0x10:2DD, 0x20:2HD) */
    uint32_t disk_size;         /* ディスク全体のサイズ */
    uint32_t track_offset[164]; /* 各トラックへのオフセットテーブル */
} D88Header;

/* D88 セクタヘッダ (16バイト / 0x10) */
typedef struct {
    uint8_t  c;                 /* シリンダ番号 (C) */
    uint8_t  h;                 /* ヘッド番号 (H) */
    uint8_t  r;                 /* セクタ番号 (R) */
    uint8_t  n;                 /* セクタサイズコード (0:128, 1:256, 2:512, 3:1024) */
    uint16_t num_sectors;       /* このトラック内のセクタ数 */
    uint8_t  density;           /* 記録密度 (0x00:倍密度, 0x40:単密度) */
    uint8_t  deleted;           /* 削除フラグ */
    uint8_t  status;            /* FDCステータス */
    uint8_t  reserved[5];       /* 予約領域 */
    uint16_t data_size;         /* このセクタのデータ部バイト数 */
} D88SectorHeader;
#pragma pack(pop)

/* ファイルをメモリに読み込むヘルパー関数 */
static uint8_t *load_file(const char *path, size_t *out_size) {
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        perror(path);
        return NULL;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        perror("fseek");
        fclose(fp);
        return NULL;
    }
    long sz = ftell(fp);
    if (sz <= 0) {
        fprintf(stderr, "Error: File '%s' is empty or invalid.\n", path);
        fclose(fp);
        return NULL;
    }
    rewind(fp);

    uint8_t *buf = malloc((size_t)sz);
    if (!buf) {
        perror("malloc");
        fclose(fp);
        return NULL;
    }
    if (fread(buf, 1, (size_t)sz, fp) != (size_t)sz) {
        perror("fread");
        free(buf);
        fclose(fp);
        return NULL;
    }
    fclose(fp);
    *out_size = (size_t)sz;
    return buf;
}

/* 現在ファイルポインタ位置（セクタデータ先頭）に書き込む */
static int write_sector_data_at_current_pos(FILE *fd88, uint16_t sec_data_size, const uint8_t *src, size_t bytes_to_copy) {
    if (sec_data_size == 0 || bytes_to_copy > sec_data_size) {
        fprintf(stderr, "Error: Invalid sector data size (%u) or copy size (%zu).\n",
                sec_data_size, bytes_to_copy);
        return -1;
    }

    /* 読み込み直後の書き込み切り替えを確実に定義済みにする */
    if (fseek(fd88, 0, SEEK_CUR) != 0) {
        perror("fseek");
        return -1;
    }

    uint8_t *sec_buf = calloc(1, sec_data_size);
    if (!sec_buf) {
        perror("calloc");
        return -1;
    }
    memcpy(sec_buf, src, bytes_to_copy);

    if (fwrite(sec_buf, 1, sec_data_size, fd88) != sec_data_size) {
        perror("fwrite");
        free(sec_buf);
        return -1;
    }
    /* 書き込み直後に読み込みへ戻る場合に備えてフラッシュ＋シーク */
    fflush(fd88);
    fseek(fd88, 0, SEEK_CUR);

    free(sec_buf);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 3 || argc > 4) {
        fprintf(stderr, "Usage: %s <target.d88> <boot.bin> [kernel.bin]\n", argv[0]);
        return 1;
    }

    const char *d88_path    = argv[1];
    const char *boot_path   = argv[2];
    const char *kernel_path = (argc == 4) ? argv[3] : NULL;

    size_t boot_size = 0;
    uint8_t *boot_data = load_file(boot_path, &boot_size);
    if (!boot_data) return 1;

    size_t kernel_size = 0;
    uint8_t *kernel_data = NULL;
    if (kernel_path) {
        kernel_data = load_file(kernel_path, &kernel_size);
        if (!kernel_data) {
            free(boot_data);
            return 1;
        }
    }

    FILE *fd88 = fopen(d88_path, "r+b");
    if (!fd88) {
        perror(d88_path);
        free(boot_data);
        free(kernel_data);
        return 1;
    }

    D88Header header;
    if (fread(&header, sizeof(D88Header), 1, fd88) != 1) {
        fprintf(stderr, "Failed to read D88 header.\n");
        fclose(fd88);
        free(boot_data);
        free(kernel_data);
        return 1;
    }

    int boot_written = 0;
    size_t kernel_written = 0;

    for (int trk = 0; trk < 164; trk++) {
        uint32_t trk_offset = header.track_offset[trk];
        if (trk_offset == 0) continue;

        if (fseek(fd88, (long)trk_offset, SEEK_SET) != 0) {
            perror("fseek track");
            goto cleanup_error;
        }

        uint16_t num_sectors = 0;
        for (uint16_t s = 0; ; s++) {
            D88SectorHeader sec_hdr;
            if (fread(&sec_hdr, sizeof(D88SectorHeader), 1, fd88) != 1) {
                fprintf(stderr, "Unexpected EOF while reading sector header (trk=%d, s=%u).\n", trk, s);
                goto cleanup_error;
            }
            if (s == 0) {
                num_sectors = sec_hdr.num_sectors;
                if (num_sectors == 0) break;
            }
            if (s >= num_sectors) break;

            uint16_t expected_sec_size = (sec_hdr.n <= 3) ? (uint16_t)(128U << sec_hdr.n) : sec_hdr.data_size;
            uint16_t sec_data_size = (sec_hdr.data_size != 0) ? sec_hdr.data_size : expected_sec_size;

            /* 1. ブートセクタ (C=0, H=0, R=1) の書き込み */
            if (!boot_written && sec_hdr.c == 0 && sec_hdr.h == 0 && sec_hdr.r == 1) {
                if (boot_size > sec_data_size) {
                    fprintf(stderr, "Error: boot.bin (%zu bytes) exceeds R=1 sector size (%u bytes).\n",
                            boot_size, sec_data_size);
                    goto cleanup_error;
                }
                if (write_sector_data_at_current_pos(fd88, sec_data_size, boot_data, boot_size) != 0) {
                    goto cleanup_error;
                }
                printf("[Boot]   Wrote %zu bytes -> C=%u, H=%u, R=%u (size=%u)\n",
                       boot_size, sec_hdr.c, sec_hdr.h, sec_hdr.r, sec_data_size);
                boot_written = 1;
            }
            /* 2. 本体バイナリ (C=0, H=0, R=1 書き込み後の後続セクタ) の書き込み */
            else if (boot_written && kernel_data && kernel_written < kernel_size) {
                size_t remain = kernel_size - kernel_written;
                size_t chunk = (remain < sec_data_size) ? remain : sec_data_size;

                if (write_sector_data_at_current_pos(fd88, sec_data_size, kernel_data + kernel_written, chunk) != 0) {
                    goto cleanup_error;
                }
                printf("[Kernel] Wrote %zu bytes -> C=%u, H=%u, R=%u (remain=%zu, chunk=%zu)\n",
                       chunk, sec_hdr.c, sec_hdr.h, sec_hdr.r, remain, chunk);
                kernel_written += chunk;
            }
            /* 3. 書き込み不要なセクタはデータサイズ分シークしてスキップ */
            else {
                if (fseek(fd88, (long)sec_data_size, SEEK_CUR) != 0) {
                    perror("fseek skip");
                    goto cleanup_error;
                }
            }
        }

        if (boot_written && (!kernel_data || kernel_written >= kernel_size)) {
            break;
        }
    }

    if (!boot_written) {
        fprintf(stderr, "Error: Boot sector (C=0, H=0, R=1) not found.\n");
        goto cleanup_error;
    }
    if (kernel_data && kernel_written < kernel_size) {
        fprintf(stderr, "Error: Disk capacity exceeded! Wrote %zu / %zu bytes.\n",
                kernel_written, kernel_size);
        goto cleanup_error;
    }

    printf("Done! Total kernel bytes written: %zu\n", kernel_written);
    fclose(fd88);
    free(boot_data);
    free(kernel_data);
    return 0;

cleanup_error:
    fclose(fd88);
    free(boot_data);
    free(kernel_data);
    return 1;
}