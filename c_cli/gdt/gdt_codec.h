#pragma once
#include <errno.h>
#include <gdt/gdt_core.h>
#include <gdt/gdt_records.h>

//Math

/*
static unsigned char collatz(uint64_t arg_num) {
    uint64_t cycle = 0;
    while (arg_num != 1) {
        if (arg_num == 0) {
            arg_num = 1;
            cycle += 63;
        } else if (arg_num % 2 == 0) {
            arg_num /= 2;
            cycle++;
        } else {
            arg_num *= 3;
            arg_num++;
            arg_num /= 2;
            cycle += 2;
        }
    }
    return (unsigned char)cycle;
} 
*/

static uint64_t ull_collatz(uint64_t arg_num) {
    uint64_t cycle = 0;
    while (arg_num != 1) {
        if (arg_num == 0) {
            arg_num = 1;
            cycle += 63;
        } else if (arg_num % 2 == 0) {
            arg_num /= 2;
            cycle++;
        } else {
            arg_num *= 3;
            arg_num++;
            arg_num /= 2;
            cycle += 2;
        }
    }
    return cycle;
} 

static uint64_t mix64(uint64_t x) {
    x ^= x >> 33; x *= 0xff51afd7ed558ccdULL;
    x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ULL;
    x ^= x >> 33;
    return x;
}
// AES Implementation

static const uint8_t sbox[256] = {
    0x63,0x7c,0x77,0x7b,0xf2,0x6b,0x6f,0xc5,0x30,0x01,0x67,0x2b,0xfe,0xd7,0xab,0x76,
    0xca,0x82,0xc9,0x7d,0xfa,0x59,0x47,0xf0,0xad,0xd4,0xa2,0xaf,0x9c,0xa4,0x72,0xc0,
    0xb7,0xfd,0x93,0x26,0x36,0x3f,0xf7,0xcc,0x34,0xa5,0xe5,0xf1,0x71,0xd8,0x31,0x15,
    0x04,0xc7,0x23,0xc3,0x18,0x96,0x05,0x9a,0x07,0x12,0x80,0xe2,0xeb,0x27,0xb2,0x75,
    0x09,0x83,0x2c,0x1a,0x1b,0x6e,0x5a,0xa0,0x52,0x3b,0xd6,0xb3,0x29,0xe3,0x2f,0x84,
    0x53,0xd1,0x00,0xed,0x20,0xfc,0xb1,0x5b,0x6a,0xcb,0xbe,0x39,0x4a,0x4c,0x58,0xcf,
    0xd0,0xef,0xaa,0xfb,0x43,0x4d,0x33,0x85,0x45,0xf9,0x02,0x7f,0x50,0x3c,0x9f,0xa8,
    0x51,0xa3,0x40,0x8f,0x92,0x9d,0x38,0xf5,0xbc,0xb6,0xda,0x21,0x10,0xff,0xf3,0xd2,
    0xcd,0x0c,0x13,0xec,0x5f,0x97,0x44,0x17,0xc4,0xa7,0x7e,0x3d,0x64,0x5d,0x19,0x73,
    0x60,0x81,0x4f,0xdc,0x22,0x2a,0x90,0x88,0x46,0xee,0xb8,0x14,0xde,0x5e,0x0b,0xdb,
    0xe0,0x32,0x3a,0x0a,0x49,0x06,0x24,0x5c,0xc2,0xd3,0xac,0x62,0x91,0x95,0xe4,0x79,
    0xe7,0xc8,0x37,0x6d,0x8d,0xd5,0x4e,0xa9,0x6c,0x56,0xf4,0xea,0x65,0x7a,0xae,0x08,
    0xba,0x78,0x25,0x2e,0x1c,0xa6,0xb4,0xc6,0xe8,0xdd,0x74,0x1f,0x4b,0xbd,0x8b,0x8a,
    0x70,0x3e,0xb5,0x66,0x48,0x03,0xf6,0x0e,0x61,0x35,0x57,0xb9,0x86,0xc1,0x1d,0x9e,
    0xe1,0xf8,0x98,0x11,0x69,0xd9,0x8e,0x94,0x9b,0x1e,0x87,0xe9,0xce,0x55,0x28,0xdf,
    0x8c,0xa1,0x89,0x0d,0xbf,0xe6,0x42,0x68,0x41,0x99,0x2d,0x0f,0xb0,0x54,0xbb,0x16
};

typedef union {
    uint64_t words;
    uint32_t small_word[2];
    uint8_t bytes[8];
} AES_arr;

static uint32_t schedule[60];
static uint8_t inv_sbox[256];

static uint8_t gmul(uint8_t a, uint8_t b) {
    uint8_t p = 0;
    for (int i = 0; i < 8; i++) {
        if (b & 1) {p ^= a;}
        a = (uint8_t)((a << 1) ^ ((a & 0x80) ? 0x1b : 0x00));
        b >>= 1;
    }
    return p;
}

static void initial_xor(const uint64_t password_hash[4], const char plain_text_chunk[16], AES_arr out_buff[2]) {
    for (size_t i = 0; i < 2; i++) {
        for (size_t k = 0; k < 8; k++) {
            out_buff[i].bytes[k] = (uint8_t)plain_text_chunk[(8 * i) + k];
        }
        out_buff[i].words ^= password_hash[i];
    }
}

static const uint8_t rcon[7] = {0x01,0x02,0x04,0x08,0x10,0x20,0x40};

static uint32_t round_key(AES_arr previous_round_key[4], size_t index) {
    uint32_t word = previous_round_key[3].small_word[1];

    if (index % 8 == 0) {
        uint8_t *bytes = (uint8_t *)&word;
        uint8_t first_byte = bytes[0];
        bytes[0] = sbox[bytes[1]] ^ rcon[index/8 - 1];
        bytes[1] = sbox[bytes[2]];
        bytes[2] = sbox[bytes[3]];
        bytes[3] = sbox[first_byte];
    } else if (index % 8 == 4) {
        uint8_t *bytes = (uint8_t *)&word;
        bytes[0] = sbox[bytes[0]];
        bytes[1] = sbox[bytes[1]];
        bytes[2] = sbox[bytes[2]];
        bytes[3] = sbox[bytes[3]];
    }

    word ^= previous_round_key[0].small_word[0];
    for (size_t k = 0; k < 7; k++) {
        previous_round_key[k / 2].small_word[k % 2] = previous_round_key[(k + 1) / 2].small_word[(k + 1) % 2];
    }
    previous_round_key[3].small_word[1] = word;

    return word;
}

static bool cipher_initilized = false;

static void init_cipher(const uint64_t password_hash[4]) {
    if (cipher_initilized) {return;}
    AES_arr previous_round_key[4];
    memcpy(previous_round_key, password_hash, 32);
    memcpy(schedule, password_hash, 32);
    for (size_t index = 8; index < 60; index++) {
        schedule[index] = round_key(previous_round_key, index);
    }
    for (size_t i = 0; i < 256; i++) {
        inv_sbox[sbox[i]] = (uint8_t)i;
    }
    cipher_initilized = true;
}

static void SubBytes_n_ShiftRows(AES_arr block[2], char mode) {
    uint8_t *list = (uint8_t *)block;
    uint8_t tmp;
    switch (mode) {
        case 'e':
            for (size_t i = 0; i < 8; i++) {
                block[0].bytes[i] = sbox[block[0].bytes[i]];
                block[1].bytes[i] = sbox[block[1].bytes[i]]; 
            }
            tmp=list[1]; list[1]=list[5]; list[5]=list[9]; list[9]=list[13]; list[13]=tmp;
            tmp=list[2]; list[2]=list[10]; list[10]=tmp; tmp=list[6]; list[6]=list[14]; list[14]=tmp;
            tmp=list[15]; list[15]=list[11]; list[11]=list[7]; list[7]=list[3]; list[3]=tmp;
            break;
        case 'd':
            tmp=list[13]; list[13]=list[9]; list[9]=list[5]; list[5]=list[1]; list[1]=tmp;
            tmp=list[2]; list[2]=list[10]; list[10]=tmp; tmp=list[6]; list[6]=list[14]; list[14]=tmp;
            tmp=list[3]; list[3]=list[7]; list[7]=list[11]; list[11]=list[15]; list[15]=tmp;
            for (size_t i = 0; i < 8; i++) {
                block[0].bytes[i] = inv_sbox[block[0].bytes[i]];
                block[1].bytes[i] = inv_sbox[block[1].bytes[i]];
            }
            break;
        default:
            fprintf(stderr, "\x1b[1;31mIncorrect Argument: SubBytes_n_ShiftRows(block, mode).\n                                                          ^^^^\n\x1b[1;31m Use 'e' or 'd' for mode.\x1b[0m\n");
            exit(1);
    } 
}

static void MixColumns(AES_arr block[2], char mode) {
    uint8_t *list = (uint8_t *)block;
    switch (mode) {
        case 'e':
            for (size_t c = 0; c < 4; c++) {
                uint8_t *col = list + (c * 4);
                uint8_t a0 = col[0], a1 = col[1], a2 = col[2], a3 = col[3];
                col[0] = (uint8_t)(gmul(a0,2) ^ gmul(a1,3) ^ a2 ^ a3);
                col[1] = (uint8_t)(a0 ^ gmul(a1,2) ^ gmul(a2,3) ^ a3);
                col[2] = (uint8_t)(a0 ^ a1 ^ gmul(a2,2) ^ gmul(a3,3));
                col[3] = (uint8_t)(gmul(a0,3) ^ a1 ^ a2 ^ gmul(a3,2));
            }
            break;
        case 'd':
            for (size_t c = 0; c < 4; c++) {
                uint8_t *col = list + (c * 4);
                uint8_t a0 = col[0], a1 = col[1], a2 = col[2], a3 = col[3];
                col[0] = (uint8_t)(gmul(a0,14) ^ gmul(a1,11) ^ gmul(a2,13) ^ gmul(a3,9));
                col[1] = (uint8_t)(gmul(a0,9) ^ gmul(a1,14) ^ gmul(a2,11) ^ gmul(a3,13));
                col[2] = (uint8_t)(gmul(a0,13) ^ gmul(a1,9) ^ gmul(a2,14) ^ gmul(a3,11));
                col[3] = (uint8_t)(gmul(a0,11) ^ gmul(a1,13) ^ gmul(a2,9) ^ gmul(a3,14));
            }
            break;
        default:
            fprintf(stderr, "\x1b[1;31mIncorrect Argument: MixColumns(block, mode).\n                                                ^^^^\n\x1b[1;31m Use 'e' or 'd' for mode.\x1b[0m\n");
            exit(1);
    }
}

static void encrypt_block(AES_arr block[2], const uint64_t password_hash[4], const char plain_text_chunk[16]) {
    initial_xor(password_hash, plain_text_chunk, block);

    for (size_t round = 0; round < 14; round++) {
        SubBytes_n_ShiftRows(block, 'e');
        if (round != 13) {
            MixColumns(block, 'e');
        }
        block[0].small_word[0] ^= schedule[4 * round + 4];
        block[0].small_word[1] ^= schedule[4 * round + 5];
        block[1].small_word[0] ^= schedule[4 * round + 6];
        block[1].small_word[1] ^= schedule[4 * round + 7];
    }
}

static void decrypt_block(AES_arr block[2], const char cipher_text_chunk[16]) {
    uint8_t *list = (uint8_t *)block;
    for (size_t i = 0; i < 16; i++) {
        list[i] = (uint8_t)cipher_text_chunk[i];
    }

    block[0].small_word[0] ^= schedule[56];
    block[0].small_word[1] ^= schedule[57];
    block[1].small_word[0] ^= schedule[58];
    block[1].small_word[1] ^= schedule[59];

    for (size_t round = 13; round >= 1; round--) {
        SubBytes_n_ShiftRows(block, 'd');
        block[0].small_word[0] ^= schedule[4 * round];
        block[0].small_word[1] ^= schedule[4 * round + 1];
        block[1].small_word[0] ^= schedule[4 * round + 2];
        block[1].small_word[1] ^= schedule[4 * round + 3];
        MixColumns(block, 'd');
    }

    SubBytes_n_ShiftRows(block, 'd');

    block[0].small_word[0] ^= schedule[0];
    block[0].small_word[1] ^= schedule[1];
    block[1].small_word[0] ^= schedule[2];
    block[1].small_word[1] ^= schedule[3];
}

static const uint64_t encryption_key[4] = {0x6AC31CE4DBF21165, 0x7C1471C7CF3D1491, 0x78EED932464C5C53, 0x4AB60E3920FAC3EB};

uint64_t *get_password_hash(const char* password, uint64_t password_hash[4]) {
    uint64_t pass_hash = 257;
    size_t pass_len = strlen(password);
    if (pass_len == 0) {
        fprintf(stderr, "\x1b[1;31mInvalid password!\x1b[0m\n");
        exit(1);
    }
    for (size_t k = 0; k < pass_len; k++) {
        pass_hash += (uint64_t)password[k];
        pass_hash *= (257 + (k * 2));
    }
    uint64_t pass_array[4] = {257};
    for (size_t k = 0; k < 4; k++) {
        pass_array[k] ^= encryption_key[k];
        pass_array[k] ^= (uint64_t)sbox[(pass_array[k] % 256)];
        pass_array[k] ^= ((uint64_t)sbox[((pass_array[k] + 17) % 256)] << 8);
        pass_array[k] ^= ((uint64_t)sbox[((pass_array[k] + 37) % 256)] << 16);
        pass_array[k] ^= ((uint64_t)sbox[((pass_array[k] + 41) % 256)] << 24);
    }
    for (uint64_t round = 0; round < 100; round++) {
        for (size_t i = 0; i < pass_len; i++) {
            AES_arr passblock[4] = {{0}, {0}, {0}, {0}};
            for (size_t k = 0; k < 4; k++) {
                pass_array[k] ^= ((uint64_t)password[i] << ((i + (8 * k)) % 64));
                pass_array[k] += (uint64_t)password[i];
                uint64_t num = pass_hash + ((round * (uint64_t)pass_len + (uint64_t)i) * 4 + (uint64_t)k + 1) * 0x9E3779B97F4A7C15ULL;
                uint64_t mixed = mix64(num);
                pass_array[k] *= (mixed % 2 == 0)? mixed - 1 : mixed;
                pass_array[k] += ull_collatz(num);
                passblock[k].words = pass_array[k];
            }
            if (i % 2 == 0) {
                uint32_t tmp = passblock[0].small_word[0];
                for (uint8_t k = 0; k < 3; k++) {
                    passblock[k].small_word[0] = passblock[k + 1].small_word[0];
                }
                passblock[3].small_word[0] = tmp;
            }
            SubBytes_n_ShiftRows(passblock, 'e');
            MixColumns(passblock, 'e');
            MixColumns(passblock+2, 'e');
            SubBytes_n_ShiftRows(passblock+2, 'e');
            memcpy(pass_array, passblock, 32);
        } 
    } 
    uint8_t *bytes = (uint8_t *)pass_array;
    for (size_t i = 0; i < 16; i++) {
        size_t j = 0;
        while (j < i) {
            if (bytes[i] == bytes[j]) {
                bytes[i]++;
                j = 0;
            } else {
                j++;
            }
        }
    }
    memcpy(password_hash, pass_array, 32);
    init_cipher(password_hash);
    return password_hash;
}

bool encrypt_file(FILE *src, FILE *dst, const uint64_t password_hash[4]) {
    fseek_64bit(src, 0, SEEK_END);
    long long length = ftell_64bit(src);
    if (length < 0) {
        return false;
    }
    fseek_64bit(src, 0, SEEK_SET);
    char text[16] = {0};
    long long remaining = length;
    uint8_t counter = 0;
    while (remaining) {
        switch (counter) {
            case 0:
                fprintf(stdout, "\x1b[1;32m\r - Encrypting DB - [%.2lf%% / 100.00%%]\x1b[0m", (double)((length - remaining) * 100) / (double)length);
                fflush(stdout);
                break;
            case 64:
                fprintf(stdout, "\x1b[1;32m\r \\ Encrypting DB \\ [%.2lf%% / 100.00%%]\x1b[0m", (double)((length - remaining) * 100) / (double)length);
                fflush(stdout);
                break;
            case 128:
                fprintf(stdout, "\x1b[1;32m\r | Encrypting DB | [%.2lf%% / 100.00%%]\x1b[0m", (double)((length - remaining) * 100) / (double)length);
                fflush(stdout);
                break;
            case 192:
                fprintf(stdout, "\x1b[1;32m\r / Encrypting DB / [%.2lf%% / 100.00%%]\x1b[0m", (double)((length - remaining) * 100) / (double)length);
                fflush(stdout);
                break;
            default:
                break;
        }
        long long block_len = 16;
        if (remaining < 16) {
            block_len = remaining;
            memcpy(text + block_len, password_hash, (size_t)(16 - block_len));
        }
        if (fread(text, 1, (size_t)block_len, src) != (size_t)block_len) {
            fprintf(stdout, "\x1b[0m\n");
            return false;
        }
        AES_arr block[2] = {0};
        encrypt_block(block, password_hash, text);
        if (fwrite(block, 1, sizeof(block), dst) != sizeof(block)) {
            fprintf(stdout, "\x1b[0m\n");
            return false;
        }
        memset(text, 0, sizeof(text));
        remaining -= block_len;
        counter++;
    }
    if (length % 16 == 0) {
        memcpy(text, password_hash, 16);

        AES_arr block[2] = {0};
        encrypt_block(block, password_hash, text);

        if (fwrite(block, 1, sizeof(block), dst) != sizeof(block)) {
            fprintf(stdout, "\x1b[0m\n");
            return false;
        }
    }
    fprintf(stdout, "\x1b[1;32m\r<| DB Encrypted |> [100.00%% / 100.00%%]\x1b[0m\n");
    return true;
}

#define  WRONG_PASSWORD  0b001
#define  UNENCRYPTED     0b010
#define  FILE_CORRUPTED  0b100

bool decrypt_file(FILE *src, FILE *dst, const uint64_t password_hash[4], uint8_t *flag_error) {
    *flag_error = 0;
    fseek_64bit(src, 0, SEEK_END);
    long long length = ftell_64bit(src);
    if (length < 0 || (length % 16) != 0) {
        if (length % 16) {
            *flag_error |= UNENCRYPTED;
        }
        *flag_error |= FILE_CORRUPTED;
        return false;
    }
    fseek_64bit(src, -(long long)16, SEEK_END);
    AES_arr last_block[2] = {0};
    char last_text[16] = {0};
    if (fread(last_text, 1, sizeof(last_text), src) != (size_t)16) {
        return false;
    }
    decrypt_block(last_block, last_text);
    const uint8_t *hash = (const uint8_t *)password_hash;
    size_t pad = 0;
    for (size_t n = 16; n >= 1; n--) {
        if (memcmp((uint8_t *)last_block + 16 - n, hash, n) == 0) {
            pad = n;
            break;
        }
    }
    if (!pad) {
        *flag_error |= WRONG_PASSWORD; 
        return false;
    }
    fseek_64bit(src, 0, SEEK_SET);
    size_t cycle = length / 16;
    char text[16] = {0};
    uint8_t counter = 0;
    for (size_t k = 0; k < cycle - 1; k++) {
        switch (counter) {
            case 0:
                fprintf(stdout, "\x1b[1;32m\r - Decrypting DB - [%.2lf%% / 100.00%%]\x1b[0m", (double)(k * 100) / (double)cycle);
                fflush(stdout);
                break;
            case 64:
                fprintf(stdout, "\x1b[1;32m\r \\ Decrypting DB \\ [%.2lf%% / 100.00%%]\x1b[0m", (double)(k * 100) / (double)cycle);
                fflush(stdout);
                break;
            case 128:
                fprintf(stdout, "\x1b[1;32m\r | Decrypting DB | [%.2lf%% / 100.00%%]\x1b[0m", (double)(k * 100) / (double)cycle);
                fflush(stdout);
                break;
            case 192:
                fprintf(stdout, "\x1b[1;32m\r / Decrypting DB / [%.2lf%% / 100.00%%]\x1b[0m", (double)(k * 100) / (double)cycle);
                fflush(stdout);
                break;
            default:
                break;
        }
        if (fread(text, 1, sizeof(text), src) != (size_t)16) {
            fprintf(stdout, "\x1b[0m\n");
            return false;
        }
        AES_arr block[2] = {0};
        decrypt_block(block, text);
        if (fwrite(block, 1, sizeof(block), dst) != sizeof(block)) {
            fprintf(stdout, "\x1b[0m\n");
            return false;
        }
        memset(text, 0, sizeof(text));
        counter++;
    }
    bool ret = (fwrite(last_block, 1, 16 - pad, dst) == (16 - pad));
    if (ret) { 
        fprintf(stdout, "\x1b[1;32m\r<| DB Decrypted |> [100.00%% / 100.00%%]");
    } 
    fprintf(stdout, "\x1b[0m\n"); 
    return ret; 
}

void change_password(const char *password, uint64_t password_hash[4]) {
    cipher_initilized = false;
    get_password_hash(password, password_hash);
    return;
}

// ------------------
// Compression Functions

#define OFFSET_BITS 4
#define RECALL_BITS 12
#define HASH_BITS (RECALL_BITS - 1)
#define HASH2(a, b) ((((((uint32_t)(a) & 0xFF) << 8) | ((uint32_t)(b) & 0xFF)) * 2654435761u) >> (32 - HASH_BITS))


typedef struct huffman {
    uint32_t code;
    uint8_t length;
} huffman;

static const huffman huff_arr[] = {
    {202, 8}, {0, 4}, {10, 5}, {11, 5}, {12, 5}, {1, 4}, {13, 5}, {14, 5},
    {15, 5}, {2, 4}, {3, 4}, {16, 5}, {4, 4}, {74, 7}, {75, 7}, {76, 7},
    {77, 7}, {78, 7}, {79, 7}, {80, 7}, {81, 7}, {82, 7}, {83, 7}, {84, 7},
    {85, 7}, {86, 7}, {87, 7}, {88, 7}, {89, 7}, {1048474, 20}, {1048475, 20}, {1048476, 20},
    {203, 8}, {1048477, 20}, {1048478, 20}, {1048479, 20}, {1048480, 20}, {1048481, 20}, {16378, 14}, {1048482, 20},
    {1048483, 20}, {1048484, 20}, {1048485, 20}, {16379, 14}, {1048486, 20}, {1048487, 20}, {4090, 12}, {1048488, 20},
    {1012, 10}, {2042, 11}, {1013, 10}, {4091, 12}, {1014, 10}, {1015, 10}, {1016, 10}, {1017, 10},
    {2043, 11}, {1018, 10}, {1048489, 20}, {1048490, 20}, {1048491, 20}, {1048492, 20}, {1048493, 20}, {1048494, 20},
    {1048495, 20}, {90, 7}, {452, 9}, {453, 9}, {454, 9}, {91, 7}, {455, 9}, {204, 8},
    {205, 8}, {92, 7}, {206, 8}, {207, 8}, {208, 8}, {209, 8}, {210, 8}, {211, 8},
    {212, 8}, {213, 8}, {214, 8}, {456, 9}, {457, 9}, {215, 8}, {1048496, 20}, {1019, 10},
    {1048497, 20}, {93, 7}, {216, 8}, {1048498, 20}, {1048499, 20}, {1048500, 20}, {1048501, 20}, {1048502, 20},
    {1048503, 20}, {217, 8}, {94, 7}, {1020, 10}, {218, 8}, {219, 8}, {34, 6}, {458, 9},
    {95, 7}, {220, 8}, {96, 7}, {221, 8}, {222, 8}, {35, 6}, {97, 7}, {98, 7},
    {4092, 12}, {99, 7}, {100, 7}, {223, 8}, {459, 9}, {36, 6}, {16380, 14}, {460, 9},
    {2044, 11}, {224, 8}, {225, 8}, {1048504, 20}, {1048505, 20}, {1048506, 20}, {1048507, 20}, {1048508, 20},
    {1048509, 20}, {1048510, 20}, {1048511, 20}, {1048512, 20}, {1048513, 20}, {1048514, 20}, {1048515, 20}, {1048516, 20},
    {1048517, 20}, {1048518, 20}, {1048519, 20}, {1048520, 20}, {1048521, 20}, {1048522, 20}, {1048523, 20}, {1048524, 20},
    {1048525, 20}, {1048526, 20}, {1048527, 20}, {1048528, 20}, {1048529, 20}, {1048530, 20}, {1048531, 20}, {1048532, 20},
    {1048533, 20}, {1048534, 20}, {1048535, 20}, {1048536, 20}, {1048537, 20}, {1048538, 20}, {1048539, 20}, {1048540, 20},
    {1048541, 20}, {1048542, 20}, {1048543, 20}, {1048544, 20}, {1048545, 20}, {1048546, 20}, {1048547, 20}, {1048548, 20},
    {4093, 12}, {461, 9}, {462, 9}, {463, 9}, {464, 9}, {465, 9}, {466, 9}, {467, 9},
    {468, 9}, {469, 9}, {470, 9}, {471, 9}, {472, 9}, {473, 9}, {474, 9}, {475, 9},
    {476, 9}, {477, 9}, {478, 9}, {479, 9}, {480, 9}, {481, 9}, {482, 9}, {483, 9},
    {484, 9}, {485, 9}, {486, 9}, {487, 9}, {488, 9}, {489, 9}, {490, 9}, {491, 9},
    {492, 9}, {493, 9}, {494, 9}, {495, 9}, {496, 9}, {497, 9}, {498, 9}, {499, 9},
    {500, 9}, {501, 9}, {502, 9}, {503, 9}, {504, 9}, {505, 9}, {1048549, 20}, {16381, 14},
    {1048550, 20}, {1048551, 20}, {8188, 13}, {1048552, 20}, {1048553, 20}, {1048554, 20}, {1048555, 20}, {1048556, 20},
    {1048557, 20}, {1048558, 20}, {1048559, 20}, {1048560, 20}, {1048561, 20}, {1048562, 20}, {1048563, 20}, {1048564, 20},
    {1048565, 20}, {1048566, 20}, {1048567, 20}, {1048568, 20}, {1048569, 20}, {1048570, 20}, {1048571, 20}, {1048572, 20},
    {1048573, 20}, {1048574, 20}, {1048575, 20}, {524224, 19}, {524225, 19}, {524226, 19}, {524227, 19}, {524228, 19},
    {524229, 19}, {524230, 19}, {524231, 19}, {524232, 19}, {524233, 19}, {524234, 19}, {524235, 19}, {524236, 19},
};

static uint16_t count[21] = {0};
static uint8_t symbol[256];
static bool decode_lookup_created = false;

void create_lookup(void){
    uint16_t pos = 0;
    for (int len = 1; len <= 20; len++) {
        for (int ch = 0; ch < 256; ch++) {
            if (huff_arr[ch].length == len) {
                symbol[pos++] = (uint8_t)ch;
                count[len]++;
            }
        }
    }
    decode_lookup_created = true;
}

typedef struct bit_reader {
    uint8_t byte;
    uint8_t bits_left;
} bit_reader;

static int8_t get_bit(FILE *fp, bit_reader *pos) {
    if (!(pos->bits_left)) {
        int ch = fgetc(fp);
        if (ch == EOF) {
            return -1;
        }
        pos->byte = (uint8_t)ch;
        pos->bits_left = 8;
    }
    int8_t bit = ((pos->byte >> (pos->bits_left - 1)) & 1);
    pos->bits_left--;
    return bit;
}

bool huffpack(unsigned char ch, uint8_t byte_buffer[638], uint64_t *bit_count) {
    uint8_t offset_bit = 0;
    uint16_t buffer_pos = 0;
    huffman seq_bits = huff_arr[ch];
    if (seq_bits.length > 20) {
        return false;
    }
    uint8_t cycle = seq_bits.length / 8;
    uint32_t code_write = (seq_bits.code << (((cycle + 1) * 8) - seq_bits.length));
    buffer_pos = (uint16_t)((*bit_count) / 8);
    offset_bit = (uint8_t)((*bit_count) % 8);
    switch (offset_bit) {
        case 0:
            for (uint8_t p = cycle; p > 0; p--) {
                byte_buffer[buffer_pos++] |= (uint8_t)(code_write >> (p * 8));
            }
            byte_buffer[buffer_pos++] |= (uint8_t)code_write;
            break;
        default:
            for (uint8_t p = cycle; p > 0; p--) {
                byte_buffer[buffer_pos++] |= (uint8_t)(code_write >> ((p * 8) + offset_bit));
            }
            byte_buffer[buffer_pos++] |= (uint8_t)(code_write >> (offset_bit));
            byte_buffer[buffer_pos++] |= (uint8_t)(code_write << (8 - offset_bit));
            break;
    }
    (*bit_count) += seq_bits.length;
    return true;
}

bool huffunpack(int *ch, bit_reader *pos, FILE* fp) {
    if (!decode_lookup_created)    {create_lookup();}
    uint32_t code = 0;
    uint32_t match = 0;
    uint16_t sym_strt = 0;
    int is_char = -1;
    for (int len = 1; len < 21; len++) {
        int8_t bit = get_bit(fp, pos);
        if (bit < 0) {
            return false;
        }
        code = (code << 1) | (uint32_t)bit;
        if (code >= match && (code - match) < count[len]) {
            is_char = symbol[sym_strt + (code - match)];
            break;
        }
        sym_strt += count[len];
        match += count[len];
        match <<= 1;
    }
    if (is_char < 0) {
        return false;
    }
    *ch = is_char;
    return true;
}

bool lz77_compress(FILE *fpin, FILE *fpout) {
    if (!fpin || !fpout) {return false;}
    if (fseek_64bit(fpin, 0, SEEK_SET) != 0) {return false;}
    int16_t cursor_buff[1 << OFFSET_BITS] = {EOF};
    uint8_t previous_buff[1 << RECALL_BITS] = {0};
    uint16_t hash_head[1 << HASH_BITS] = {0};
    uint16_t hash_prev[1 << RECALL_BITS] = {0};
    uint16_t write_pos = 0; 
    int seen = EOF;
    int cursor_bytes = 0;
    while (cursor_bytes < (1 << OFFSET_BITS) && (seen = fgetc(fpin)) != EOF) {
        cursor_buff[cursor_bytes++] = seen;
    }
    uint8_t cursor_lim = (1 << OFFSET_BITS);
    if (cursor_bytes < (1 << (OFFSET_BITS - 2))) {
        fputc(0, fpout); 
        fputc(0, fpout); 
        fputc(cursor_bytes, fpout);
        uint64_t bitcount = 0;
        uint8_t byte_buffer[638] = {0};
        for (int k = 0; k < cursor_bytes; k++) {
            if (!huffpack((unsigned char)cursor_buff[k], byte_buffer, &bitcount)) {
                errno = EIO;
                return false;
            }
            cursor_buff[k] = EOF;
        }
        int lim = (int)((bitcount + 7) / 8);
        for (int l = 0; l < lim; l++) {
            fputc((int)byte_buffer[l], fpout);
        }
        return true;
    }
    while (cursor_bytes < cursor_lim && cursor_lim != (1 << (OFFSET_BITS - 2))) {
        cursor_lim >>= 1;
        if (cursor_bytes > cursor_lim) {
            fseek_64bit(fpin, -(long long)(cursor_bytes - cursor_lim), SEEK_CUR);
        }
    }
    for (int k = cursor_lim; k < (1 << OFFSET_BITS); k++) {
        cursor_buff[k] = EOF;
    }
    int history_bytes = 0;
    int new_char = cursor_buff[(cursor_lim - 1)];
    uint8_t literal_buffer[255] = {0};
    uint8_t literal_count = 0;
    uint8_t counter = 0;
    while (cursor_buff[0] != EOF) {
        switch (counter) {
            case 0:
                fprintf(stdout, "\x1b[1;36m\r - Compacting DB -\x1b[0m");
                fflush(stdout);
                break;
            case 64:
                fprintf(stdout, "\x1b[1;36m\r \\ Compacting DB \\\x1b[0m");
                fflush(stdout);
                break;
            case 128:
                fprintf(stdout, "\x1b[1;36m\r | Compacting DB |\x1b[0m");
                fflush(stdout);
                break;
            case 192:
                fprintf(stdout, "\x1b[1;36m\r / Compacting DB /\x1b[0m");
                fflush(stdout);
                break;
            default:
                break;
        }
        uint16_t flags = 0;
        uint8_t best_cand_len = 0;
        uint16_t cand_slot = hash_head[HASH2(cursor_buff[0], cursor_buff[1])] - 1;
        if (cand_slot != UINT16_MAX) {
            uint32_t distance = ((uint32_t)(write_pos - cand_slot)) & ((1 << RECALL_BITS) - 1);
            if (!distance) {distance = (1 << RECALL_BITS);}
            while (distance < (uint32_t)history_bytes + 1) {
                if (cursor_buff[0] == previous_buff[cand_slot]) {
                    uint8_t length = 0;
                    while ((uint32_t)(length + 1) < distance && length + 1 < cursor_lim && cursor_buff[length + 1] == previous_buff[(cand_slot + length + 1) & ((1 << RECALL_BITS) - 1)]) {
                        length++;
                    }
                    if (best_cand_len < length) {
                        best_cand_len = length;
                        flags = (uint16_t)((length << RECALL_BITS) + distance - 1);
                    }
                    if (best_cand_len == cursor_lim - 1) {
                        break;
                    }
                }
                if (!hash_prev[cand_slot]) {
                    break;
                }
                distance += hash_prev[cand_slot];
                cand_slot = (uint16_t)(((uint32_t)cand_slot - hash_prev[cand_slot]) & ((1 << RECALL_BITS) - 1));
            }
        }
        if (flags || literal_count == 255) {
            if (literal_count) {
                fputc(0, fpout);
                fputc(0, fpout);
                fputc(literal_count, fpout);
                uint64_t bitcount = 0;
                uint8_t byte_buffer[638] = {0};
                for (int k = 0; k < literal_count; k++) {
                    if (!huffpack(literal_buffer[k], byte_buffer, &bitcount)) {
                        errno = EIO;
                        return false;
                    }
                    literal_buffer[k] = 0;
                }
                for (int l = 0; (uint64_t)l < ((bitcount + 7) / 8); l++) {
                    fputc((int)byte_buffer[l], fpout);
                }
            }
            if (flags) {
                literal_count = 0;
                fwrite(&flags, sizeof(flags), 1, fpout);
            } else {
                literal_buffer[0] = (uint8_t)cursor_buff[0];
                literal_count = 1;
            }
        } else {
            literal_buffer[literal_count++] = (uint8_t)cursor_buff[0];
        }
        for (int tok = 0; tok < best_cand_len + 1 && cursor_buff[0] != EOF; tok++) {
            new_char = fgetc(fpin);
            uint32_t old_key = HASH2(previous_buff[write_pos], previous_buff[((uint32_t)write_pos + 1) & ((1 << RECALL_BITS) - 1)]);
            uint32_t ins_key = HASH2(cursor_buff[0], cursor_buff[1]);
            if (history_bytes == (1 << RECALL_BITS) && hash_head[old_key] == (uint16_t)(write_pos + 1)) {
                hash_head[old_key] = 0;
            }
            hash_prev[write_pos] = (uint16_t)(hash_head[ins_key] ? (((uint32_t)write_pos - (hash_head[ins_key] - 1)) & ((1 << RECALL_BITS) - 1)) : 0);
            hash_head[ins_key] = (uint16_t)(write_pos + 1);
            previous_buff[write_pos++] = (uint8_t)cursor_buff[0];
            write_pos %= (1 << RECALL_BITS);
            if (history_bytes < (1 << RECALL_BITS)) {
                history_bytes++;
            }
            for (int k = 0; k < (cursor_lim - 1); k++) {
                cursor_buff[k] = cursor_buff[k+1];
            }
            cursor_buff[(cursor_lim - 1)] = new_char; 
        } 
        counter++;
    }
    if (literal_count) {
        fputc(0, fpout);
        fputc(0, fpout);
        fputc(literal_count, fpout);
        uint64_t bitcount = 0;
        uint8_t byte_buffer[638] = {0};
        for (int k = 0; k < literal_count; k++) {
            if (!huffpack(literal_buffer[k], byte_buffer, &bitcount)) {
                errno = EIO;
                return false;
            }
            literal_buffer[k] = 0;
        }
        for (int l = 0; (uint64_t)l < ((bitcount + 7) / 8); l++) {
            fputc((int)byte_buffer[l], fpout);
        }
    }
    fprintf(stdout, "\x1b[1;36m\r<| DB Compacted |>\x1b[0m\n");
    return true;
}

bool lz77_decompress(FILE *fpin, FILE *fpout) {
    if (!fpin || !fpout) {return false;}
    fseek_64bit(fpin, 0, SEEK_SET);
    uint8_t flag_bytes[(1 << RECALL_BITS)] = {0};
    uint16_t write_pos = 0; 
    uint16_t flag = 0; 
    uint8_t counter = 0;
    while (fread(&flag, sizeof(flag), 1, fpin)) {
        switch (counter) {
            case 0:
                fprintf(stdout, "\x1b[1;36m\r - Loading DB -\x1b[0m");
                fflush(stdout);
                break;
            case 64:
                fprintf(stdout, "\x1b[1;36m\r \\ Loading DB \\\x1b[0m");
                fflush(stdout);
                break;
            case 128:
                fprintf(stdout, "\x1b[1;36m\r | Loading DB |\x1b[0m");
                fflush(stdout);
                break;
            case 192:
                fprintf(stdout, "\x1b[1;36m\r / Loading DB /\x1b[0m");
                fflush(stdout);
                break;
            default:
                break;
        }
        int offset = (flag & ((1 << RECALL_BITS) - 1));
        int length = (flag >> RECALL_BITS);
        if (!flag) {
            int16_t count = fgetc(fpin);
            bit_reader ref_pos = {0,0};
            if (count == EOF) {
                goto fileformaterr;
            }
            for (int k = 0; k < count; k++) {
                int ch = EOF;
                if (!huffunpack(&ch, &ref_pos, fpin)) {
                    goto fileformaterr;
                }
                fputc(ch, fpout);
                flag_bytes[write_pos++] = (uint8_t)ch;
                write_pos %= (1 << RECALL_BITS);
            }
            counter++;
            continue;
        }
        for (int k = 0; k < (length + 1); k++) {
            int chk = flag_bytes[(write_pos - (offset + 1)) & ((1 << RECALL_BITS) - 1)];
            flag_bytes[write_pos++] = chk;
            write_pos %= (1 << RECALL_BITS);
            fputc(chk, fpout);
        }
        counter++;
    }
    fprintf(stdout, "\x1b[1;36m\r<| DB Loaded |>\x1b[0m\n");
    return true;
    fileformaterr:
    fprintf(stdout, "\x1b[1;31m\r[_>] Failed (X)\x1b[0m\n");
    errno = EINVAL;
    return false;
}
static bool is_valid_password(const char *password) {
    if (password == NULL) {
        return false;
    }
    #define LENGTH 0x01
    #define SPECIAL_CH 0x02
    #define NUMBER 0x04
    #define ALPHABET 0x08
    uint8_t reason_flag = SPECIAL_CH | NUMBER | ALPHABET;
    if (strlen(password) < 13) {
        reason_flag |= LENGTH;
    }
    for (const char *p = password; *p != '\0'; p++) {
        unsigned char c = (unsigned char)*p;
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
            reason_flag &= ~ALPHABET;
        } else if (c >= '0' && c <= '9') {
            reason_flag &= ~NUMBER;
        } else if (c >= 33 && c <= 126) {
            reason_flag &= ~SPECIAL_CH;
        }
    }
    if (reason_flag) {
        fprintf(stderr, "\x1b[1;31mInvalid Password: '%s'.", password);
        if (reason_flag & LENGTH) {
            fprintf(stderr, "Password length must be at least 13 characters. ");
        }
        if (reason_flag & ALPHABET) {
            fprintf(stderr, "Password must contain atleast 1 alphabetical character. ");
        }
        if (reason_flag & NUMBER) {
            fprintf(stderr, "Password must contain atleast 1 numerical character. ");
        }
        if (reason_flag & SPECIAL_CH) {
            fprintf(stderr, "Password must contain atleast 1 special character. ");
        }
        fprintf(stderr, "\x1b[0m\n");
        return false;
    }
    return true;
}
bool save_database(const char *src_filename, const char *password, uint64_t password_hash[4]) {
    #define ORIGINAL_TMP 0b1
    #define ORIGINAL_ENC 0b10
    if (!lock_fp) {
        fprintf(stderr, "\x1b[1;31mFailed to save '%s': the database was unexpectedly closed.\x1b[0m\n", src_filename);
        return false;        
    }
    if (fflush(lock_fp) == EOF || fseek_64bit(lock_fp, 0, SEEK_SET) != 0) {
        fprintf(stderr, "\x1b[1;31mFailed to save '%s'.\x1b[0m\n", src_filename);
        return false;
    }
    size_t file_len = strlen(src_filename);
    uint8_t original = 0;
    char alt_tmpname[] = "__tmp__.tmpbin3";
    char *tmpname = malloc(file_len + 3);
    if (tmpname == NULL) {
        tmpname = alt_tmpname;
        original |= ORIGINAL_TMP; 
    } else {
        memcpy(tmpname, src_filename, file_len - 6);
        tmpname[file_len - 6] = '\0';
        strcat(tmpname, ".tmpbin3");
    }
    FILE *tmpfile = fopen(tmpname, "w+b");
    if (tmpfile == NULL) {
        fprintf(stderr, "\x1b[1;31mFailed to save '%s'.\x1b[0m\n", src_filename);
        if (!(original & ORIGINAL_TMP)) {free(tmpname);}
        return false;
    }
    if (!lz77_compress(lock_fp, tmpfile) || fflush(tmpfile) == EOF) {
        fprintf(stderr, "\x1b[1;31mFailed to save '%s'.\x1b[0m\n", src_filename);
        fclose(tmpfile);
        remove(tmpname);
        if (!(original & ORIGINAL_TMP)) {free(tmpname);}
        return false;
    }
    FILE *newtmp_file = tmpfile;
    char *newtmp_name = tmpname;
    if (password) {
        char alt_encname[] = "__enc__.encbin3";
        char *encname = malloc(file_len + 3);
        if (encname == NULL) {
            encname = alt_encname;
            original |= ORIGINAL_ENC;
        } else {
            memcpy(encname, src_filename, file_len - 6);
            encname[file_len - 6] = '\0';
            strcat(encname, ".encbin3");            
        }
        FILE *encfile = fopen(encname, "w+b");
        bool enc_failed = false;
        if (encfile == NULL) {
            fprintf(stderr, "\x1b[1;31mFailed to save '%s'.\x1b[0m\n", src_filename);
            enc_failed = true;
        } else if (!encrypt_file(tmpfile, encfile, password_hash) || fflush(encfile) == EOF) {
            fprintf(stderr, "\x1b[1;31mFailed to save '%s'.\x1b[0m\n", src_filename);
            fclose(encfile);
            remove(encname);
            enc_failed = true;
        }
        fclose(tmpfile);
        remove(tmpname);
        if (enc_failed) {
            if (!(original & ORIGINAL_ENC)) {free(encname);}
            if (!(original & ORIGINAL_TMP)) {free(tmpname);}
            return false;
        }
        if (!(original & ORIGINAL_TMP)) {free(tmpname);}
        original &= ~ORIGINAL_TMP;
        newtmp_file = encfile;
        newtmp_name = encname;
    }
    int removed = 0;
    if (fclose(newtmp_file) == EOF || ((removed = remove(src_filename)) != 0 && errno != ENOENT)) {
        if (removed != 0)     {perror("\x1b[1;31mError");}
        fprintf(stderr, "\x1b[1;31mFailed to save '%s'.\x1b[0m\n", src_filename);
        remove(newtmp_name);
        if (!original) {free(newtmp_name);}
        return false;
    }
    int rm = 0;
    int attempt = 0;
    while ((rm = rename(newtmp_name, src_filename)) != 0) {
        attempt++;
        if (attempt == 3) {
            FILE *in = fopen(newtmp_name, "rb");
            FILE *out = fopen(src_filename, "wb");
            bool copied = (in != NULL && out != NULL && copy_file(in, out));
            if (in != NULL)     {fclose(in);}
            if (out != NULL && fclose(out) == EOF) {copied = false;}
            if (copied) {
                fprintf(stderr, "\x1b[1;33mDatabase saved through recovery. Previous state may or may not persist.\x1b[0m\n");
                remove(newtmp_name);
                rm = 0;
            } else {
                fprintf(stderr, "\x1b[1;31mRecords have been permanently corrupted! Find Backup copy: '%s' in %s.\x1b[0m\n", newtmp_name, (original & ((password != NULL) ? ORIGINAL_ENC : ORIGINAL_TMP)) ? "current terminal directory" : "the original file directory");
            }
            break;
        }
    }
    if (!original) {free(newtmp_name);}
    return (rm == 0);
}

bool load_database(const char *src_filename, const char *password, uint64_t password_hash[4]) {
    if (!acquire_exclusive_lock(src_filename)) {
        bool file_sharing_error = false;

        #ifdef _WIN32
        unsigned long lock_err = GetLastError();
        file_sharing_error = (lock_err == ERROR_SHARING_VIOLATION);
        #else
        int lock_err = errno;
        file_sharing_error = (lock_err == EWOULDBLOCK);
        #endif

        if (file_sharing_error) {
            fprintf(stderr, "\x1b[1;31mFile: '%s' already open in separate instance. \n\x1b[1;33mClose the parallel instance and try again.\x1b[0m\n", src_filename);
        } else {
            #ifdef _WIN32
            fprintf(stderr, "\x1b[1;31mFailed to open database lock for '%s' (Win32 error %lu).\x1b[0m\n", src_filename, lock_err);
            #else
            fprintf(stderr, "\x1b[1;31mFailed to open database lock for '%s': %s\x1b[0m\n", src_filename, strerror(lock_err));
            #endif
        }
        return false;
    }
    if (password != NULL) {
        get_password_hash(password, password_hash);
    }
    release_previous_hash();
    lock_fp = fopen_lock_file("r+b");
    FILE *srcfile = fopen(src_filename, "rb");
    if (srcfile == NULL || lock_fp == NULL) {
        if (lock_fp != NULL && srcfile == NULL && errno == ENOENT) {
            if (!write_profile_data(NULL, 0)) { 
                fprintf(stderr, "\x1b[1;31mFailed to create '%s'.\x1b[0m\n", src_filename);
                return false;
            }
            if (!save_database(src_filename, password, password_hash)) { 
                fprintf(stderr, "\x1b[1;31mFailed to create '%s'.\x1b[0m\n", src_filename);
                return false;
            }
            return true; 
        }
        if (srcfile)    {fclose(srcfile);}
        release_exclusive_lock();
        fprintf(stderr, "\x1b[1;31mFailed to load '%s'.\x1b[0m\n", src_filename);
        return false;
    }
    FILE *encrypted = srcfile;
    char *tmpname = NULL;
    if (password) {
        size_t file_len = strlen(src_filename);
        tmpname = malloc((file_len + 3) * sizeof(char));
        if (tmpname == NULL) {
            fclose(srcfile);
            fprintf(stderr, "\x1b[1;31mFailed to load '%s'.\x1b[0m\n", src_filename);
            return false;
        }
        memcpy(tmpname, src_filename, file_len - 6);
        tmpname[file_len - 6] = '\0';
        strcat(tmpname, ".tmpbin3");
        FILE *tmpfile = fopen(tmpname, "w+b");
        if (tmpfile == NULL) {
            fclose(srcfile);
            free(tmpname);
            fprintf(stderr, "\x1b[1;31mFailed to load '%s'.\x1b[0m\n", src_filename);
            return false;            
        }
        uint8_t flag_error = 0;
        if (!decrypt_file(encrypted, tmpfile, password_hash, &flag_error)) {
            if (flag_error & WRONG_PASSWORD) {
                fprintf(stderr, "\x1b[1;31mIncorrect password for '%s'.\x1b[0m\n", src_filename);
            } else if (flag_error & UNENCRYPTED) {
                fprintf(stderr, "\x1b[1;31m'%s' is not password-protected. Open it without a password.\x1b[0m\n", src_filename);
            } else /*if (flag_error & FILE_CORRUPTED)*/ {
                fprintf(stderr, "\x1b[1;31mFailed to load '%s': the file may be corrupted.\x1b[0m\n", src_filename);
            }
            fclose(encrypted);
            fclose(tmpfile);
            remove(tmpname);
            free(tmpname);
            return false;
        }
        fclose(encrypted);
        encrypted = tmpfile;
    }
    ftruncate_64bit(fileno(lock_fp), 0);
    fseek_64bit(lock_fp, 0, SEEK_SET);
    fseek_64bit(encrypted, 0, SEEK_SET);
    bool loaded = lz77_decompress(encrypted, lock_fp);
    fclose(encrypted);
    if (tmpname) {remove(tmpname); free(tmpname);}
    if (!loaded || fflush(lock_fp) == EOF) {
        fprintf(stderr, "\x1b[1;31mFailed to load '%s': the file may be corrupted or password protected.\x1b[0m\n", src_filename);
        return false;
    }
    fseek_64bit(lock_fp, 0, SEEK_SET);
    long long records = get_profile_count(src_filename);
    if (records < 0) {
        fprintf(stderr, "\x1b[1;31mFailed to load '%s': the file may be corrupted.\x1b[0m\n", src_filename);
        return false;
    }
    if (records > MAX_PROFILE_RECORDS) {
        fprintf(stderr, "\x1b[1;33mUnsupported record count. Count exceeds maximum record count (%lld).\x1b[0m\n", MAX_PROFILE_RECORDS);
        return false;
    }
    for (long long i = 0; i < records; i++) {
        profile ls = {NULL, NULL, NULL, NULL, {0}, 0};
        ls.name          = read_string(lock_fp);
        ls.phone_no      = read_string(lock_fp);
        ls.qualification = read_string(lock_fp);
        ls.job_role      = read_string(lock_fp);
        bool read_ok = (ls.name != NULL && ls.phone_no != NULL && ls.qualification != NULL && ls.job_role != NULL &&
                        fread(&ls.birthdate, sizeof(date_t), 1, lock_fp) == 1 && fread(&ls.gender, sizeof(ls.gender), 1, lock_fp) == 1);
        if (read_ok)   {read_ok = is_date_valid(ls.birthdate, modiftag);}
        bool hashed = read_ok && add_hash_entry(profile_hash(ls));
        release_string(ls.name);
        release_string(ls.phone_no);
        release_string(ls.qualification);
        release_string(ls.job_role);
        if (!read_ok) {
            release_previous_hash();
            fprintf(stderr, "\x1b[1;31mFailed to load '%s': record %lld is corrupted.\x1b[0m\n", src_filename, i);
            return false;
        }
        if (!hashed) {
            release_previous_hash();
            fprintf(stderr, "\x1b[1;31mFailed to load '%s': memory allocation failed.\x1b[0m\n", src_filename);
            return false;
        }        
    }
    bool consistent = (records > 0) ? (get_profile_count(src_filename) == records) : file_size_consistent(lock_fp);
    if (!consistent) {
        release_previous_hash();
        fprintf(stderr, "\x1b[1;31mFailed to load '%s': record lengths or record count do not match the file size.\x1b[0m\n", src_filename);
        return false;
    }
    return true;
}
