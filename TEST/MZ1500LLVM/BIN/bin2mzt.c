#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <input.bin> <output.mzt> [name] [load_hex] [exec_hex]\n", argv[0]);
        return 1;
    }

    const char *bin_path  = argv[1];
    const char *mzt_path  = argv[2];
    const char *prog_name = (argc >= 4) ? argv[3] : "MAIN";
    uint16_t load_addr    = (argc >= 5) ? (uint16_t)strtol(argv[4], NULL, 16) : 0x1200;
    uint16_t exec_addr    = (argc >= 6) ? (uint16_t)strtol(argv[5], NULL, 16) : load_addr;

    // バイナリファイルの読み込み
    FILE *fp_in = fopen(bin_path, "rb");
    if (!fp_in) {
        perror("fopen input");
        return 1;
    }
    fseek(fp_in, 0, SEEK_END);
    long file_size = ftell(fp_in);
    fseek(fp_in, 0, SEEK_SET);

    if (file_size < 0 || file_size > 0xFFFF) {
        fprintf(stderr, "Error: Invalid binary size (%ld bytes)\n", file_size);
        fclose(fp_in);
        return 1;
    }

    uint8_t *data = malloc((size_t)file_size);
    if (!data) {
        perror("malloc");
        fclose(fp_in);
        return 1;
    }
    if (fread(data, 1, (size_t)file_size, fp_in) != (size_t)file_size) {
        perror("fread");
        free(data);
        fclose(fp_in);
        return 1;
    }
    fclose(fp_in);

    // 128バイトヘッダの構築
    uint8_t header[128] = {0};
    header[0] = 0x01; // 0x01 = OBJ (マシン語)

    // ファイル名（最大16文字 + 0x0D + 0x20パディング = 17バイト）
    memset(&header[1], 0x20, 17);
    size_t name_len = strlen(prog_name);
    if (name_len > 16) name_len = 16;
    memcpy(&header[1], prog_name, name_len);
    header[1 + name_len] = 0x0D;

    // サイズ・ロードアドレス・実行アドレス（リトルエンディアン格納）
    uint16_t size16 = (uint16_t)file_size;
    header[0x12] = size16 & 0xFF;
    header[0x13] = (size16 >> 8) & 0xFF;
    header[0x14] = load_addr & 0xFF;
    header[0x15] = (load_addr >> 8) & 0xFF;
    header[0x16] = exec_addr & 0xFF;
    header[0x17] = (exec_addr >> 8) & 0xFF;

    // .mzt ファイルの書き出し
    FILE *fp_out = fopen(mzt_path, "wb");
    if (!fp_out) {
        perror("fopen output");
        free(data);
        return 1;
    }
    fwrite(header, 1, sizeof(header), fp_out);
    fwrite(data, 1, (size_t)file_size, fp_out);

    fclose(fp_out);
    free(data);
    return 0;
}
