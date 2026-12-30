#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

//#define SIZE 8192/2 //0x2000

#define TRACKS          160
#define SECTORS_PER_TRK 16
#define SECTOR_SIZE     256
#define D88_HEADER_SIZE 0x2B0
#define SEC_HEADER_SIZE 16

#define SIZE (SECTORS_PER_TRK * SECTOR_SIZE)

void write_d88_sector(FILE *fp, uint8_t c, uint8_t h, uint8_t r, const uint8_t *data) {
    uint8_t sec_hdr[SEC_HEADER_SIZE] = {0};
    sec_hdr[0] = c;
    sec_hdr[1] = h;
    sec_hdr[2] = r;
    sec_hdr[3] = 0x01;
    sec_hdr[4] = SECTORS_PER_TRK;
    sec_hdr[5] = 0x00;
    sec_hdr[6] = 0x00;
    sec_hdr[7] = 0x00;
    sec_hdr[8] = 0x00;
    sec_hdr[14] = SECTOR_SIZE & 0xFF;
    sec_hdr[15] = (SECTOR_SIZE >> 8);

    fwrite(sec_hdr, 1, SEC_HEADER_SIZE, fp);

    uint8_t inv_data[SECTOR_SIZE];
    for (int i = 0; i < SECTOR_SIZE; i++) {
        inv_data[i] = data[i] ^ 0xFF;
    }
    fwrite(inv_data, 1, SECTOR_SIZE, fp);
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        printf("Usage: %s <input.bin> <output.d88> [exec_addr_hex] [start_block_hex] [pad_bytes_hex]\n", argv[0]);
        printf("For 0x8000 load & exec: %s main.bin boot.d88 8000 03 1000\n", argv[0]);
        return 1;
    }

    const char *in_file  = argv[1];
    const char *out_file = argv[2];
    uint16_t exec_addr   = (argc >= 4) ? (uint16_t)strtol(argv[3], NULL, 16) : 0x8000;
    uint8_t  start_block = (argc >= 5) ? (uint8_t)strtol(argv[4], NULL, 16)  : 0x03;
    uint16_t pad_bytes   = (argc >= 6) ? (uint16_t)strtol(argv[5], NULL, 16) : 0x1000;

    FILE *fin = fopen(in_file, "rb");
    if (!fin) { perror("Input file open error"); return 1; }
    fseek(fin, 0, SEEK_END);
    long bin_size = ftell(fin);
    fseek(fin, 0, SEEK_SET);

    long total_size = pad_bytes + bin_size;
    int num_blocks = (total_size + 0x1FFF) / SIZE;

    uint8_t *prog_buf = calloc(num_blocks, SIZE);
    // 先頭から pad_bytes 分だけ空けてバイナリを配置
    fread(prog_buf + pad_bytes, 1, bin_size, fin);
    fclose(fin);

    uint8_t *disk_data = calloc(TRACKS * SECTORS_PER_TRK, SECTOR_SIZE);

    // --- トラック1・セクタ1 (0x13C0) に IPLPRO 配置 ---
    uint8_t *ipl = &disk_data[16 * SECTOR_SIZE];
    ipl[0x00] = 0x01;
    memcpy(&ipl[0x01], "IPLPRO Z88DK APP\x0D", 17);

    uint16_t load_size = (uint16_t)(num_blocks);// * SIZE);
//    ipl[0x14] = load_size & 0xFF;
//    ipl[0x15] = (load_size >> 8) & 0xFF;

    ipl[0x18] = exec_addr & 0xFF;
    ipl[0x19] = (exec_addr >> 8) & 0xFF;

    uint16_t start_sector = 32; // Track 2, Sector 1 = 0x24C0
    ipl[0x1E] = start_sector & 0xFF;
    ipl[0x1F] = (start_sector >> 8) & 0xFF;

/*	num_blocks = 3;
    for (int i = 0; i < num_blocks-1; i++) {
        ipl[0x20 + i] = start_block*0 + i;
    }
    ipl[0x20 + num_blocks-1] = 0xFF;
*/
	ipl[0x20] = 0x4;	// 8000
	ipl[0x21] = 0x5;	// a000
	ipl[0x22] = 0x6;	// c000
//	ipl[0x23] = 0x7;
	ipl[0x23] = 0xff;

//	ipl[0x30] = 0x0c;
//    for (int i = 0; i < 8; i++) {
//        ipl[0x30 + i] = 0x08*0+(uint8_t)i/2;
//    }
	ipl[0x30 + 0] = 0x00; //0
	ipl[0x30 + 1] = 0x01; //2
	ipl[0x30 + 2] = 0x02; //4
	ipl[0x30 + 3] = 0x03; //6
	ipl[0x30 + 4] = 0x4; //8
	ipl[0x30 + 5] = 0x5; //a
	ipl[0x30 + 6] = 0x06; //c
//	ipl[0x30 + 7] = 0x07; //e

    memset(&ipl[0x80], 0xBF, 128);

    // --- トラック2・セクタ1 (0x24C0) にデータ配置 ---
//    memcpy(&disk_data[start_sector * SECTOR_SIZE], prog_buf, num_blocks * 0x2000);
/*	for(int i=0; i < num_blocks * SECTORS_PER_TRK; ++i){
	    memcpy(&disk_data[(start_sector+i) * SECTOR_SIZE], prog_buf + SECTOR_SIZE * i, SIZE);
	}*/

	for(int i=0 ; i < num_blocks * SECTORS_PER_TRK * SECTOR_SIZE / SIZE; i+=2){
	    memcpy(&disk_data[(start_sector * SECTOR_SIZE) +i * SIZE], prog_buf + SIZE * (i+1), SIZE);
	    memcpy(&disk_data[(start_sector * SECTOR_SIZE) + (i+1) * SIZE], prog_buf + SIZE * i, SIZE);
	}

    free(prog_buf);

    FILE *fout = fopen(out_file, "wb");
    if (!fout) { perror("Output file open error"); free(disk_data); return 1; }

    uint8_t d88_hdr[D88_HEADER_SIZE] = {0};
    strcpy((char *)d88_hdr, "MZ2500_BOOT");
    d88_hdr[0x1A] = 0x00;
    d88_hdr[0x1B] = 0x10;

    uint32_t track_size = SECTORS_PER_TRK * (SEC_HEADER_SIZE + SECTOR_SIZE);
    uint32_t total_disk_size = D88_HEADER_SIZE + (TRACKS * track_size);

    d88_hdr[0x1C] = total_disk_size & 0xFF;
    d88_hdr[0x1D] = (total_disk_size >> 8) & 0xFF;
    d88_hdr[0x1E] = (total_disk_size >> 16) & 0xFF;
    d88_hdr[0x1F] = (total_disk_size >> 24) & 0xFF;

    for (int t = 0; t < TRACKS; t++) {
        uint32_t offset = D88_HEADER_SIZE + (t * track_size);
        int pos = 0x20 + (t * 4);
        d88_hdr[pos + 0] = offset & 0xFF;
        d88_hdr[pos + 1] = (offset >> 8) & 0xFF;
        d88_hdr[pos + 2] = (offset >> 16) & 0xFF;
        d88_hdr[pos + 3] = (offset >> 24) & 0xFF;
    }

    fwrite(d88_hdr, 1, D88_HEADER_SIZE, fout);

    for (int t = 0; t < TRACKS; t++) {
        uint8_t c = t / 2;
        uint8_t h = (t % 2);

        for (int s = 0; s < SECTORS_PER_TRK; s++) {
            int lba = t * SECTORS_PER_TRK + s;
            write_d88_sector(fout, c, h, s + 1, &disk_data[lba * SECTOR_SIZE]);
		}

/*        for (int s = 2; s < SECTORS_PER_TRK; s+=2) {
            int lba = t * SECTORS_PER_TRK + s + 1;
            write_d88_sector(fout, c, h, s + 1, &disk_data[lba * SECTOR_SIZE]);
            lba = t * SECTORS_PER_TRK + s;
            write_d88_sector(fout, c, h, s + 1, &disk_data[lba * SECTOR_SIZE]);
        }*/
    }

    fclose(fout);
    free(disk_data);

    printf("Success: %s (%ld bytes) -> %s (Exec: 0x%04X, Block: 0x%02X, Pad: 0x%04X)\n",
           in_file, bin_size, out_file, exec_addr, start_block, pad_bytes);
    return 0;
}
