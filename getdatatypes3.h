#pragma once
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <stdbool.h>
#include <float.h>
#include <stdarg.h>
#include <stdint.h>
#include <ctype.h>
#include <fcntl.h>
#include <time.h>

#define CSV 0x01
#define TXT 0x02
#define MAX_WIDTH 0x04
#define MAX_PROFILE_FIELD_LENGTH 94ULL
#define MAX_PROFILE_RECORDS 5534751LL

static FILE *lock_fp = NULL;

#ifdef _WIN32
#include <conio.h>
#include <sys/stat.h>
#include <io.h>
#include <windows.h>

#define read_key() _getch()

static int ftruncate_64bit(int _Filehandle, long long _Size) {
    return (int)_chsize_s(_Filehandle, _Size);
}

static long long ftell_64bit(FILE *stream) {
    return _ftelli64(stream);
}

static int fseek_64bit(FILE *stream, long long offset, int origin) {
    return _fseeki64(stream, offset, origin);
}

/*

static int get_screen_width(void) {
    CONSOLE_SCREEN_BUFFER_INFO ci;
    GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &ci);
    int cols = ci.srWindow.Right - ci.srWindow.Left + 1;
    return cols;
}

static void disable_wrap(void) {
    HANDLE stdout_handle = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(stdout_handle, &mode);
    mode &= ~ENABLE_WRAP_AT_EOL_OUTPUT;
    SetConsoleMode(stdout_handle, mode);
    fputs("\x1b[?7l", stdout);
    return;
}

static void enable_wrap(void) {
    HANDLE stdout_handle = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(stdout_handle, &mode);
    mode |= ENABLE_WRAP_AT_EOL_OUTPUT;
    SetConsoleMode(stdout_handle, mode);
    fputs("\x1b[?7h", stdout);
    return;
}

*/


// #define struct _stat64 stat

static HANDLE g_db_lock = INVALID_HANDLE_VALUE;

static void release_exclusive_lock(void) {
    if (g_db_lock != INVALID_HANDLE_VALUE) {
        CloseHandle(g_db_lock);
        g_db_lock = INVALID_HANDLE_VALUE;
    }
    if (lock_fp != NULL) {
        fclose(lock_fp);
        lock_fp = NULL;
    }
}

static bool acquire_exclusive_lock(const char *db_path) {
    release_exclusive_lock();

    size_t len = strlen(db_path);
    if (len > SIZE_MAX - 6) {return false;}

    char *lock_path = malloc(len + 6);
    if (lock_path == NULL) {return false;}

    memcpy(lock_path, db_path, len);
    memcpy(lock_path + len, ".lock", 6);

    g_db_lock = CreateFileA(lock_path, GENERIC_READ | GENERIC_WRITE | DELETE, 0, NULL, OPEN_ALWAYS, 
							FILE_ATTRIBUTE_HIDDEN | FILE_FLAG_DELETE_ON_CLOSE, NULL);

    free(lock_path);
    return (g_db_lock != INVALID_HANDLE_VALUE);
}



static FILE *fopen_lock_file(char *mode) {
    int fd = _open_osfhandle((intptr_t)g_db_lock, _O_RDWR | _O_BINARY);
    if (fd == -1) { return NULL; }
    g_db_lock = INVALID_HANDLE_VALUE;
    FILE *fp = _fdopen(fd, mode);
    if (fp == NULL) { _close(fd); }
    return fp;
}

#else
#include <termios.h>
#include <unistd.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/ioctl.h>

_Static_assert(sizeof(off_t) == 8, "off_t must be 64-bit");

#define read_key() getchar()

static int ftruncate_64bit(int _Filehandle, long long _Size) {
    return ftruncate(_Filehandle, (off_t)_Size);
}

static long long ftell_64bit(FILE *stream) {
    return (long long)ftello(stream);
}

static int fseek_64bit(FILE *stream, long long offset, int origin) {
    return fseeko(stream, offset, origin);
}

/*

static int get_screen_width(void) {
    struct winsize ws;
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws);
    int cols = ws.ws_col;
    return cols;
}

static void disable_wrap(void) {
    fputs("\x1b[?7l", stdout);
    return;
}

static void enable_wrap(void) {
    fputs("\x1b[?7h", stdout);
    return;
}

*/

static char **command_history = NULL;
static size_t cmd_hist_count = 0;

static int g_db_lock = -1;
static char *g_db_lock_path = NULL;

static void release_exclusive_lock(void) {
    if (g_db_lock >= 0) {
        unlink(g_db_lock_path);
        flock(g_db_lock, LOCK_UN);
        close(g_db_lock);
        g_db_lock = -1;
    }
    free(g_db_lock_path);
    g_db_lock_path = NULL;
    if (lock_fp != NULL) {
        fclose(lock_fp); 
        lock_fp = NULL;
    }
}

static bool acquire_exclusive_lock(const char *db_path) {
    release_exclusive_lock();

    size_t len = strlen(db_path);
    const char *slash = strrchr(db_path, '/');
    size_t dirlen = slash ? (size_t)(slash - db_path + 1) : 0;
    const char *base = slash ? slash + 1 : db_path;
    size_t baselen = len - dirlen;

    if (baselen > SIZE_MAX - 7 || dirlen > SIZE_MAX - baselen - 7) {
		return false;
	}

    char *lock_path = malloc(dirlen + baselen + 7);
    if (lock_path == NULL) {return false;}

    memcpy(lock_path, db_path, dirlen);
    lock_path[dirlen] = '.';
    memcpy(lock_path + dirlen + 1, base, baselen);
    memcpy(lock_path + dirlen + baselen + 1, ".lock", 6);

    for (int attempt = 0; attempt < 3; attempt++) {
        g_db_lock = open(lock_path, O_RDWR | O_CREAT, 0600);
        if (g_db_lock < 0) {
            int saved = errno;
            free(lock_path);
            errno = saved;
            return false;
        }
        if (flock(g_db_lock, LOCK_EX | LOCK_NB) < 0) {
            int saved = errno;
            close(g_db_lock);
            g_db_lock = -1;
            free(lock_path);
            errno = saved;
            return false;
        }
        struct stat fd_st, path_st;
        if (fstat(g_db_lock, &fd_st) == 0 && stat(lock_path, &path_st) == 0 &&
            fd_st.st_dev == path_st.st_dev && fd_st.st_ino == path_st.st_ino) {
            g_db_lock_path = lock_path;
            return true;
        }
        close(g_db_lock);
        g_db_lock = -1;
    }
	free(lock_path);
	return false;
}

static FILE *fopen_lock_file(char *mode) {
    int fd = dup(g_db_lock);
    if (fd == -1) {
        return NULL;
    }
    FILE *fp = fdopen(fd, mode);
    if (fp == NULL) {
        close(fd);
    }
    return fp;
}

#endif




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



bool is_p_int(const char* int_str, int base) {
    if (base < 2 || base > 16) {
        fprintf(stderr, "\x1b[1;33mis_p_int(const char* int_str, \x1b[1;31mint base\x1b[1;33m) expects a valid base (2,16).\x1b[0m\n");
        return false;
    }
    int d_len = (int)strlen(int_str);
    int max_d_len = 0;
    int var = INT_MAX;
    while (var > 0) {
        var /= base;
        max_d_len++;
    }
    max_d_len *= 2;
    if (d_len > max_d_len) {
        return false;
    }
    bool ret_val = true;

    for (int i = 0; i < d_len; i++) {
        if (base <= 10 && (int_str[i] > '0'+base-1 || int_str[i] < '0')) {
            ret_val = false;
            break;
        } else if (base <= 16 && !(int_str[i] >= '0' && int_str[i] <= '9') && 
                    !(int_str[i] >= 'a' && int_str[i] <= 'a'+base-11) &&
                    !(int_str[i] >= 'A' && int_str[i] <= 'A'+base-11)) {
            ret_val = false;
            break;
        }
    }
    if (strtoll(int_str, NULL, base) > (long long)INT_MAX) {
        ret_val = false;
    }
    return ret_val;
}

int digit_len(const size_t integer, const int base) {
    if (base > 16 || base < 2) {
        fprintf(stderr, "\x1b[1;31mInvalid bases - Use in range: (2,16)");
        return INT_MAX;
    }
    if (integer == 0) {
        return 1;
    }
    size_t n = integer;
    int i = 0;
    while (n > 0) {
        n /= base;
        i++;
    } 
    return i;
}

/*
static long long binary_search_int(const long long *dataset, const unsigned long long size, const long long search_value) { 
    if (dataset == NULL) {
        return -2;
    }
    unsigned long long smallest = 0, largest = size;
    while (smallest < largest) {
        // printf("%lld\n", dataset[(largest + smallest)/2]);
        if (dataset[(largest - smallest)/2 + smallest] == search_value) {
            return (largest - smallest)/2 + smallest;
        } else if (dataset[(largest - smallest)/2 + smallest] < search_value) {
            smallest += (largest - smallest)/2 + 1;
        } else {
            largest = (largest - smallest)/2 + smallest;
        }
    }
    return -1;
}

static long long binary_search_string(const char **dataset, const unsigned long long size, const char *search_str) { 
    if (dataset == NULL) {
        return -2;
    }
    unsigned long long low = 0, high = size;
    while (low < high) {
        int cmp = strcmp(dataset[(high - low)/2 + low], search_str);
        if (cmp == 0) {
            return (high - low)/2 + low;
        }
        else if (cmp < 0) {
            low += (high - low)/2 + 1;
        }
        else {
            high = (high - low)/2 + low;
        }
    }
    return -1;
}
*/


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

// ------------------

static bool copy_file(FILE *in, FILE *out) {
    int ch;
    bool ok = true;
    while ((ch = fgetc(in)) != EOF) {
        if (fputc(ch, out) == EOF) { 
            ok = false; 
            break; 
        }
    }
    if (ferror(in)) {ok = false;}
    if (fflush(out) == EOF) {ok = false;}
    return ok;
}

typedef struct date {
    uint8_t day;
    uint8_t month;
    uint16_t year;
} date_t;

typedef struct profile {
    char *name;
    char *phone_no;
    char *qualification;
    char *job_role;
    date_t birthdate;
    unsigned char gender;
} profile;


typedef struct prf_values {
    uint32_t hash;
    uint16_t size;
} prf_val;


static prf_val profile_hash(profile record) {
    uint32_t hash_number = 0;
    uint16_t proflen = 0;
    if (record.name != NULL) {
        size_t name_len = strlen(record.name);
        proflen += (uint16_t)(name_len + 1);
        for (size_t i = 0; i < name_len; i++) {
            hash_number *= 257;
            hash_number += (uint32_t)tolower((unsigned char)record.name[i]);
        }
        hash_number *= 257;
    }
    if (record.phone_no != NULL) {
        size_t phone_len = strlen(record.phone_no);
        proflen += (uint16_t)(phone_len + 1);
        for (size_t i = 0; i < phone_len; i++) {
            hash_number *= 257;
            hash_number += (uint32_t)tolower((unsigned char)record.phone_no[i]);
        }
        hash_number *= 257;
    }
    if (record.qualification != NULL) {
        size_t qual_len = strlen(record.qualification);
        proflen += (uint16_t)(qual_len + 1);
        for (size_t i = 0; i < qual_len; i++) {
            hash_number *= 257;
            hash_number += (uint32_t)tolower((unsigned char)record.qualification[i]);
        }
        hash_number *= 257;
    }
    if (record.job_role != NULL) {
        size_t job_len = strlen(record.job_role);
        proflen += (uint16_t)(job_len + 1);
        for (size_t i = 0; i < job_len; i++) {
            hash_number *= 257;
            hash_number += (uint32_t)tolower((unsigned char)record.job_role[i]);
        }
        hash_number *= 257;
    }
    hash_number *= 257;
    hash_number += ((uint32_t)(record.birthdate.day) << 24) + ((uint32_t)(record.birthdate.month) << 16) + (uint32_t)(record.birthdate.year);
    hash_number *= 257;
    hash_number += (uint32_t)record.gender;
    proflen += (uint16_t)sizeof(record.birthdate) + (uint16_t)sizeof(record.gender);
    prf_val profile = {0, 0}; 
    profile.hash = hash_number; 
    profile.size = proflen;
    return profile;
}

static prf_val *profile_hash_sequence = NULL;
static size_t profile_hash_capacity = 32;
static size_t profile_hash_count = 0;
static uint64_t profile_hash_total_size = 0;

static bool add_hash_entry(prf_val record) {
    if (!profile_hash_sequence) { 
        profile_hash_sequence = malloc(profile_hash_capacity * sizeof(prf_val));
        if (profile_hash_sequence == NULL) {
            return false;
        }
    }
    if (profile_hash_count + 2 > profile_hash_capacity) {
        size_t new_capacity = profile_hash_capacity * 2;
        if (new_capacity < profile_hash_capacity || new_capacity > (size_t)-1 / sizeof(*profile_hash_sequence)) {
            return false;
        }
        prf_val *tmp = realloc(profile_hash_sequence, new_capacity * sizeof(*profile_hash_sequence));
        if (tmp == NULL) {
            return false;
        }
        profile_hash_capacity = new_capacity;
        profile_hash_sequence = tmp;
    }
    profile_hash_sequence[profile_hash_count++] = record;
    profile_hash_total_size += (uint64_t)record.size;
    return true;
}

static bool rm_hash_entry(size_t index) {
    if (profile_hash_count == 0 || profile_hash_sequence == NULL || index >= profile_hash_count) { 
        return false;
    }
    if (profile_hash_count + 2 < profile_hash_capacity / 2) {
        size_t new_capacity = profile_hash_capacity / 2;
        prf_val *tmp = realloc(profile_hash_sequence, new_capacity * sizeof(*profile_hash_sequence));
        if (tmp == NULL) {
            return false;
        }
        profile_hash_capacity = new_capacity;
        profile_hash_sequence = tmp;
    }
    profile_hash_total_size -= (uint64_t)profile_hash_sequence[index].size;
    for (size_t i = index; i < profile_hash_count - 1; i++) {
        profile_hash_sequence[i] = profile_hash_sequence[i + 1];
    }
    profile_hash_count--;
    return true;
}

static bool ow_hash_entry(prf_val record, size_t index) {
    if (profile_hash_count == 0 || profile_hash_sequence == NULL || index >= profile_hash_count) { 
        return false;
    }
    profile_hash_total_size -= profile_hash_sequence[index].size;
    profile_hash_total_size += record.size;
    profile_hash_sequence[index] = record;
    return true;
}

void release_previous_hash(void) {
    free(profile_hash_sequence);
    profile_hash_sequence = NULL;
    profile_hash_capacity = 32;
    profile_hash_count = 0;
    profile_hash_total_size = 0;
}

static size_t str_array_count = 0;
static size_t str_array_capacity = 0;
static char **str_addresses_array = NULL;
static bool cleanup_registered = false;

static void cleanup_strings(void) {
    for (size_t i = 0; i < str_array_count; i++)
        free(str_addresses_array[i]);
    free(str_addresses_array);
    free(profile_hash_sequence);
    #ifndef _WIN32
    free(command_history);
    #endif
	release_exclusive_lock();
}


bool register_string(char *string) {
    if (!cleanup_registered) {
        if (atexit(cleanup_strings) != 0)
            return false;

        cleanup_registered = true;
    }

    if (str_array_count == str_array_capacity) {
        size_t new_capacity = (str_array_capacity == 0)? 8 : str_array_capacity * 2;

        if (new_capacity < str_array_capacity || new_capacity > (size_t)-1 / sizeof(*str_addresses_array)) {
            return false;
        }
        char **tmp = realloc(str_addresses_array, new_capacity * sizeof(*str_addresses_array));

        if (tmp == NULL) {
            return false;
        }
        str_addresses_array = tmp;
        str_array_capacity = new_capacity;
    }



    str_addresses_array[str_array_count++] = string;
    return true;
}

static void release_string(char *string) {
    if (string == NULL) return;
    for (size_t i = str_array_count; i > 0; i--) {
        if (str_addresses_array[i-1] == string) {
            str_addresses_array[i-1] = str_addresses_array[--str_array_count];
            break;
        }
    }
    free(string);
    if (str_array_capacity > 8 && str_array_count <= (str_array_capacity/2 - 1)) {
        int offset = 0;
        if (str_array_capacity % 2 == 1) {
            offset += 1;
        }
        size_t new_capacity = (str_array_count < 8)? 8 : ((str_array_capacity / 2) + offset);
        if (new_capacity > str_array_count && new_capacity >= 8) {
            char **tmp = realloc(str_addresses_array, new_capacity * sizeof(*str_addresses_array));
            if (tmp != NULL) {
                str_addresses_array = tmp;
                str_array_capacity = new_capacity;
            }
        }
    }
}

#ifndef _WIN32


bool add_to_history(char *string, unsigned int max_hist) {
    bool blank = true;
    size_t len = strlen(string);
    for (size_t i = 0; i < len; i++) {
        if (string[i] != ' ') {
            blank = false;
            break;
        }
    }
    if (blank) {
        release_string(string);
        return false;
    }
    if (command_history == NULL) {
        command_history = malloc(sizeof(*command_history));
        if (command_history == NULL) {
            release_string(string);
            return false;
        } 
    } else if (cmd_hist_count < max_hist) {
        char **tmp = realloc(command_history, (cmd_hist_count + 1) * sizeof(*command_history));
        if (tmp == NULL) {
            release_string(string);
            return false;
        }
        command_history = tmp;
    } else {
        release_string(command_history[0]);
        for (size_t k = 0; k < cmd_hist_count-1; k++) {
            command_history[k] = command_history[k+1];
        }
        cmd_hist_count--;
    }
    command_history[cmd_hist_count++] = string;
    return true;
}
#endif

char *get_string(const char *prompt, ...) {
    size_t capacity = 1;
    char *string_input = NULL;
    size_t length = 0;

    va_list args;
    va_start(args, prompt);
    vprintf(prompt, args);
    va_end(args);
    fflush(stdout);

    #ifndef _WIN32
    struct termios oldt, newt;
    int is_tty = isatty(STDIN_FILENO);
    if (is_tty) {
        tcgetattr(STDIN_FILENO, &oldt);
        newt = oldt;
        newt.c_lflag &= ~(ICANON | ECHO | ISIG);
        tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    }
    size_t cursor = 0;
    size_t hist_idx = cmd_hist_count;
    char *input_buf = NULL;
    #endif

    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        #ifndef _WIN32
        // 1. Handle Escape Sequences (Arrow keys, Delete, etc.)
        if (ch == '\x1b') {
            int c1 = getchar();
            if (c1 == '[') {
                int key = getchar();
                if (key < '@' || key > '~') {
                    while (key != EOF && (key < '@' || key > '~')) {
                        key = getchar();
                    }
                    continue;
                }
                if (key == 'C') { // Right Arrow
                    if (cursor < length) {
                        if (is_tty) {
                            printf("\x1b[1C");
                            fflush(stdout);
                        }
                        cursor++;
                    }
                    continue;
                }
                if (key == 'D') { // Left Arrow
                    if (cursor > 0) {
                        if (is_tty) {
                            printf("\x1b[1D");
                            fflush(stdout);
                        }
                        cursor--;
                    }
                    continue;
                }
                if (key == 'A' || key == 'B') {
                    if (key == 'A' && hist_idx > 0) {
                        if (hist_idx == cmd_hist_count) {
                            free(input_buf);
                            input_buf = malloc(length + 1);
                            if (input_buf) {
                                if (string_input) { 
                                    memcpy(input_buf, string_input, length); 
                                }
                                input_buf[length] = '\0';
                            }
                        }
                        hist_idx--;
                    } else if (key == 'B' && hist_idx < cmd_hist_count) {
                        hist_idx++;
                    } else {
                        continue;
                    }
                    const char *src = (hist_idx < cmd_hist_count) ? command_history[hist_idx] : (input_buf ? input_buf : "");
                    size_t len = strlen(src);
                    char *tmp = realloc(string_input, len + 1);
                    if (tmp == NULL) {
                        continue;
                    }
                    if (is_tty) {
                        if (cursor > 0) {
                            printf("\x1b[%zuD", cursor);
                        }
                        printf("\x1b[K");
                    }
                    string_input = tmp;
                    capacity = len + 1;
                    memcpy(string_input, src, len + 1);
                    length = cursor = len;
                    if (is_tty) { 
                        fwrite(string_input, 1, length, stdout); 
                        fflush(stdout); 
                    }
                    continue;
                }
                // Consume trailing '~' for keys like Delete (\x1b[3~)
                if (key >= '0' && key <= '9') {
                    getchar();
                }
            }
            continue;
        }

        // 2. Handle Backspace (ASCII 127 or 8)
        if (ch == 127 || ch == '\b') {
            if (cursor > 0) {
                memmove(string_input + cursor - 1, string_input + cursor, length - cursor);
                cursor--;
                length--;
                if (is_tty) {
                    printf("\x1b[1D");
                    fwrite(string_input + cursor, 1, length - cursor, stdout);
                    putchar(' ');
                    printf("\x1b[%zuD", length - cursor + 1);
                    fflush(stdout);
                }
            }
            continue;
        }


        if (ch == 4 || ch == 3) {
            ch = EOF;
            break;
        } else if (ch < 32) {
            continue;
        }
        #endif

        if (length + 2 > capacity) {
            if (capacity > SIZE_MAX / 2) {
                free(string_input);
                #ifndef _WIN32
                free(input_buf); 
                if (is_tty) {
                    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                }
                #endif
                return NULL;
            } 
            size_t new_capacity;
            if (capacity == 1)      new_capacity = 32;
            else                    new_capacity = capacity * 2;
            char *tmp = realloc(string_input, new_capacity);
            if (tmp == NULL) {
                fprintf(stderr, "\x1b[1;31mError: Memory allocation failed.\x1b[0m\n");
                free(string_input);
                while ((ch = getchar()) != '\n' && ch != EOF) {}
                #ifndef _WIN32
                free(input_buf); 
                if (is_tty) {
                    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                }
                #endif
                return NULL;
            }
            string_input = tmp;
            capacity = new_capacity;
        }

        #ifdef _WIN32
        string_input[length++] = (char)ch;
        #else
        // 4. Insert character at cursor and redraw shifted tail cleanly
        memmove(string_input + cursor + 1, string_input + cursor, length - cursor);
        string_input[cursor++] = (char)ch;
        length++;

        if (is_tty) {
            fwrite(string_input + cursor - 1, 1, length - cursor + 1, stdout);
            if (length > cursor) {
                printf("\x1b[%zuD", length - cursor);
            }
            fflush(stdout);
        }
        #endif
    }

    #ifndef _WIN32
    if (is_tty) {
        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
        if (ch == '\n') {
            putchar('\n');
        }
    }
    #endif

    if (ch == EOF) {
        int code = 1;
        if (ferror(stdin)) {
            perror("\n\x1b[1;31mError reading stdin");
        } else {
            fprintf(stderr, "\n\x1b[1;33mProgram Exited.\n");
            code = 0;
        }
        fprintf(stderr, "\x1b[0m");
        fflush(stderr);
        #ifndef _WIN32
        free(input_buf);
        #endif
        free(string_input);
        exit(code);
    }

    if (string_input == NULL) {
        string_input = malloc(1);
        if (string_input == NULL) {
            fprintf(stderr, "\x1b[1;31mError: Memory allocation failed.\x1b[0m\n");
            #ifndef _WIN32
            free(input_buf); 
            #endif
            return NULL;
        }
    }

    string_input[length] = '\0';

    if (length + 1 != capacity) {
        char *tmp = realloc(string_input, length + 1);
        if (tmp == NULL) {
            free(string_input);
            fprintf(stderr, "\x1b[1;31mError: Memory allocation failed.\x1b[0m\n");
            #ifndef _WIN32
            free(input_buf); 
            #endif
            return NULL;
        }
        string_input = tmp;
    }
    if (!register_string(string_input)) {
        free(string_input);
        fprintf(stderr, "\x1b[1;31mError: Memory allocation failed or Memory allocation overflow.\x1b[0m\n");
        #ifndef _WIN32
        free(input_buf); 
        #endif
        return NULL;
    }

    #ifndef _WIN32
    free(input_buf);
    #endif
    return string_input;
}


long long get_int(int _base, const char *prompt, ...) {
    if (_base > 10 || _base < 2) {
        fprintf(stderr, "\x1b[1;31mUse bases in range: 2 to 10.\x1b[0m\n");
        return LLONG_MAX;
    }    
    size_t capacity = 0;
    char *string_input = NULL;
    long long result;
    size_t length = 0;
    int ch;
    va_list args;
    va_start(args, prompt);
    vprintf(prompt, args);
    va_end(args);
    fflush(stdout);

    #ifndef _WIN32
    struct termios oldt, newt;
    int is_tty = isatty(STDIN_FILENO);
    if (is_tty) {
        tcgetattr(STDIN_FILENO, &oldt);
        newt = oldt;
        newt.c_lflag &= ~(ICANON | ECHO | ISIG);
        tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    }
    size_t cursor = 0;
    #endif


    while ((ch = getchar()) != '\n' && ch != EOF) { 
        #ifndef _WIN32
        // 1. Handle Escape Sequences (Arrow keys, Delete, etc.)
        if (ch == '\x1b') {
            int c1 = getchar();
            if (c1 == '[') {
                int key = getchar();
                if (key < '@' || key > '~') {
                    while (key != EOF && (key < '@' || key > '~')) {
                        key = getchar();
                    }
                    continue;
                }
                if (key == 'C') { // Right Arrow
                    if (cursor < length) {
                        if (is_tty) {
                            printf("\x1b[1C");
                            fflush(stdout);
                        }
                        cursor++;
                    }
                    continue;
                }
                if (key == 'D') { // Left Arrow
                    if (cursor > 0) {
                        if (is_tty) {
                            printf("\x1b[1D");
                            fflush(stdout);
                        }
                        cursor--;
                    }
                    continue;
                }
                if (key == 'A' || key == 'B') { // Up / Down Arrow
                    continue;
                }
                // Consume trailing '~' for keys like Delete (\x1b[3~)
                if (key >= '0' && key <= '9') {
                    getchar();
                }
            }
            continue;
        }

        // 2. Handle Backspace (ASCII 127 or 8)
        if (ch == 127 || ch == '\b') {
            if (cursor > 0) {
                memmove(string_input + cursor - 1, string_input + cursor, length - cursor);
                cursor--;
                length--;
                if (is_tty) {
                    printf("\x1b[1D");
                    fwrite(string_input + cursor, 1, length - cursor, stdout);
                    putchar(' ');
                    printf("\x1b[%zuD", length - cursor + 1);
                    fflush(stdout);
                }
            }
            continue;
        }

        // 3. Ignore other non-printable control characters (e.g., Ctrl+A, Tab)
        if (ch < 32) {
            continue;
        }
        #endif

        if (length + 2 > capacity) {
            if (capacity > SIZE_MAX / 2) {
                free(string_input);
                #ifndef _WIN32
                if (is_tty) {
                    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                }
                #endif
                return LLONG_MAX;
            } 
            size_t new_capacity;
            if (capacity == 0)      new_capacity = 32;
            else                    new_capacity = capacity * 2;
            char *tmp = realloc(string_input, new_capacity);
            if (tmp == NULL) {
                #ifdef _WIN32
                fprintf(stderr, "\x1b[1;31mError: Memory allocation failed.\x1b[0m\n");
                while ((ch = getchar()) != '\n' && ch != EOF) {}
                #else
                if (is_tty) {
                    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                    fprintf(stderr, "\n\x1b[1;31mError: Memory allocation failed.\x1b[0m\n");
                }
                #endif
                free(string_input);
                return LLONG_MAX;
            }
            string_input = tmp;
            capacity = new_capacity;
        }
        if (length == 0 && ch != '+' && ch != '-' && (ch < '0' || ch > (47 + _base))) {
            #ifdef _WIN32
            printf("\x1b[1;31m'%c' is not a valid integer digit.\x1b[0m\n", ch);
            while ((ch = getchar()) != '\n' && ch != EOF) { }
            #else
            if (is_tty) {
                tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                printf("\n\x1b[1;31m'%c' is not a valid integer digit.\x1b[0m\n", ch);
            }
            #endif
            free(string_input);
            return LLONG_MAX;
        } else if (length > 0 && (ch < '0' || ch > (47 + _base))) {
            #ifdef _WIN32
            printf("\x1b[1;31m'%c' is not a valid integer digit.\x1b[0m\n", ch);
            while ((ch = getchar()) != '\n' && ch != EOF) { }
            #else
            if (is_tty) {
                tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                printf("\n\x1b[1;31m'%c' is not a valid integer digit.\x1b[0m\n", ch);
            }
            #endif
            free(string_input);
            return LLONG_MAX;
        }

        #ifdef _WIN32
        string_input[length++] = (char)ch;
        #else
        // 4. Insert character at cursor and redraw shifted tail cleanly
        memmove(string_input + cursor + 1, string_input + cursor, length - cursor);
        string_input[cursor++] = (char)ch;
        length++;

        if (is_tty) {
            fwrite(string_input + cursor - 1, 1, length - cursor + 1, stdout);
            if (length > cursor) {
                printf("\x1b[%zuD", length - cursor);
            }
            fflush(stdout);
        }
        #endif
    }

    #ifndef _WIN32
    if (is_tty) {
        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
        if (ch == '\n') {
            putchar('\n');
        }
    }
    #endif
    
    if (ch == EOF) {
        if (ferror(stdin)) {
            perror("\n\x1b[1;31mError reading stdin");
        } else {
            fprintf(stderr, "\n\x1b[1;33mProgram Exited.\n");
        }
        fprintf(stderr, "\x1b[0m");
        free(string_input);
        exit(1);
    }
    if (length == 0) {
        printf("\x1b[1;31mYou did not enter any digit. Enter a valid integer.\x1b[0m\n");
        free(string_input);
        return LLONG_MAX;        
    }
    if (length == 1 && (string_input[0] == '+' || string_input[0] == '-')) {
        printf("\x1b[1;31m%c is not a valid integer digit.\x1b[0m\n", string_input[0]);
        free(string_input);
        return LLONG_MAX;
    }
    string_input[length] = '\0';
    errno = 0;
    result = strtoll(string_input, NULL, _base);
    free(string_input);
    if (errno == ERANGE) {
        printf("\x1b[1;31mInteger Overflow. Please enter a valid integer between range: (%lld, %lld).\x1b[0m\n", LLONG_MIN, LLONG_MAX);
        return LLONG_MAX;
    }
    return result;
}

double get_float(const char *prompt, ...) {
    size_t capacity = 0;
    char *string_input = NULL;
    double result;
    size_t length = 0;
    va_list args;
    va_start(args, prompt);
    vprintf(prompt, args);
    va_end(args);
    fflush(stdout);

    #ifndef _WIN32
    struct termios oldt, newt;
    int is_tty = isatty(STDIN_FILENO);
    if (is_tty) {
        tcgetattr(STDIN_FILENO, &oldt);
        newt = oldt;
        newt.c_lflag &= ~(ICANON | ECHO | ISIG);
        tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    }
    size_t cursor = 0;
    #endif

    int ch;
    bool decimal_seen = false;
    bool exponent_seen = false;
    while ((ch = getchar()) != '\n' && ch != EOF) { 
        #ifndef _WIN32
        // 1. Handle Escape Sequences (Arrow keys, Delete, etc.)
        if (ch == '\x1b') {
            int c1 = getchar();
            if (c1 == '[') {
                int key = getchar();
                if (key < '@' || key > '~') {
                    while (key != EOF && (key < '@' || key > '~')) {
                        key = getchar();
                    }
                    continue;
                }
                if (key == 'C') { // Right Arrow
                    if (cursor < length) {
                        if (is_tty) {
                            printf("\x1b[1C");
                            fflush(stdout);
                        }
                        cursor++;
                    }
                    continue;
                }
                if (key == 'D') { // Left Arrow
                    if (cursor > 0) {
                        if (is_tty) {
                            printf("\x1b[1D");
                            fflush(stdout);
                        }
                        cursor--;
                    }
                    continue;
                }
                if (key == 'A' || key == 'B') { // Up / Down Arrow
                    continue;
                }
                // Consume trailing '~' for keys like Delete (\x1b[3~)
                if (key >= '0' && key <= '9') {
                    getchar();
                }
            }
            continue;
        }

        // 2. Handle Backspace (ASCII 127 or 8)
        if (ch == 127 || ch == '\b') {
            if (cursor > 0) {
                memmove(string_input + cursor - 1, string_input + cursor, length - cursor);
                cursor--;
                length--;
                if (is_tty) {
                    printf("\x1b[1D");
                    fwrite(string_input + cursor, 1, length - cursor, stdout);
                    putchar(' ');
                    printf("\x1b[%zuD", length - cursor + 1);
                    fflush(stdout);
                }
            }
            continue;
        }

        // 3. Ignore other non-printable control characters (e.g., Ctrl+A, Tab)
        if (ch < 32) {
            continue;
        }
        #endif

        if (length + 2 > capacity) {
            if (capacity > SIZE_MAX / 2) {
                free(string_input);
                #ifndef _WIN32
                if (is_tty) {
                    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                }
                #endif
                return DBL_MAX;
            } 
            size_t new_capacity;
            if (capacity == 0)      new_capacity = 32;
            else                    new_capacity = capacity * 2;
            char *tmp = realloc(string_input, new_capacity);
            if (tmp == NULL) {
                #ifdef _WIN32
                fprintf(stderr, "\x1b[1;31mError: Memory allocation failed.\x1b[0m\n");
                while ((ch = getchar()) != '\n' && ch != EOF) { }
                #else
                if (is_tty) {
                    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                    fprintf(stderr, "\n\x1b[1;31mError: Memory allocation failed.\x1b[0m\n");
                }
                #endif
                free(string_input);
                return DBL_MAX;
            }
            string_input = tmp;
            capacity = new_capacity;
        }
        if (length == 0 && ch != '+' && ch != '-' && (ch < '0' || ch > '9')) {
            if (ch == 'E' || ch == 'e') {
                if (!exponent_seen) {
                    exponent_seen = true;
                } else {
                    #ifdef _WIN32
                    printf("\x1b[1;31m'%c' is repeated, only one exponent digit is accepted.\x1b[0m\n", ch);
                    while ((ch = getchar()) != '\n' && ch != EOF) { }
                    #else
                    if (is_tty) {
                        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                        printf("\n\x1b[1;31m'%c' is repeated, only one exponent digit is accepted.\x1b[0m\n", ch);
                    }
                    #endif
                    free(string_input);
                    return DBL_MAX;
                }
            } else if (ch == '.') {
                if (!decimal_seen) {
                    decimal_seen = true;
                } else {
                    #ifdef _WIN32
                    printf("\x1b[1;31m'%c' is repeated, only one decimal point is accepted.\x1b[0m\n", ch);
                    while ((ch = getchar()) != '\n' && ch != EOF) { }
                    #else
                    if (is_tty) {
                        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                        printf("\n\x1b[1;31m'%c' is repeated, only one decimal point is accepted.\x1b[0m\n", ch);
                    }
                    #endif
                    free(string_input);
                    return DBL_MAX;
                }
                decimal_seen = true;
            } else {
                #ifdef _WIN32
                printf("\x1b[1;31m'%c' is not a valid floating point digit.\x1b[0m\n", ch);
                while ((ch = getchar()) != '\n' && ch != EOF) { }
                #else
                if (is_tty) {
                    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                    printf("\n\x1b[1;31m'%c' is not a valid floating point digit.\x1b[0m\n", ch);
                }
                #endif
                free(string_input);
                return DBL_MAX;
            }
        } else if (length > 0 && (ch < '0' || ch > '9')) {
            if (ch == 'E' || ch == 'e') {
                if (!exponent_seen) {
                    exponent_seen = true;
                } else {
                    #ifdef _WIN32
                    printf("\x1b[1;31m'%c' is repeated, only one exponent digit is accepted.\x1b[0m\n", ch);
                    while ((ch = getchar()) != '\n' && ch != EOF) { }
                    #else
                    if (is_tty) {
                        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                        printf("\n\x1b[1;31m'%c' is repeated, only one exponent digit is accepted.\x1b[0m\n", ch);
                    }
                    #endif
                    free(string_input);
                    return DBL_MAX;
                }
            } else if (ch == '.') {
                if (!decimal_seen && !exponent_seen) {
                    decimal_seen = true;
                } else {
                    #ifdef _WIN32
                    printf("\x1b[1;31m'%c' is repeated, only one decimal point is accepted.\x1b[0m\n", ch);
                    while ((ch = getchar()) != '\n' && ch != EOF) { }
                    #else
                    if (is_tty) {
                        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                        printf("\x1b[1;31m'%c' is repeated, only one decimal point is accepted.\x1b[0m\n", ch);
                    }
                    #endif
                    free(string_input);
                    return DBL_MAX;
                }
                decimal_seen = true;
            } else if (ch == '+' || ch == '-') {
                if (string_input[length - 1] != 'e' && string_input[length - 1] != 'E') {
                    #ifdef _WIN32
                    printf("\x1b[1;31m'%c' is not a valid floating point character.\x1b[0m\n", ch);
                    while ((ch = getchar()) != '\n' && ch != EOF) { }
                    #else
                    if (is_tty) {
                        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                        printf("\x1b[1;31m'%c' is not a valid floating point character.\x1b[0m\n", ch);
                    }
                    #endif
                    free(string_input);
                    return DBL_MAX;
                }
            } else {
                #ifdef _WIN32
                printf("\x1b[1;31m'%c' is not a valid floating point digit.\x1b[0m\n", ch);
                while ((ch = getchar()) != '\n' && ch != EOF) { }
                #else
                if (is_tty) {
                    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                    printf("\x1b[1;31m'%c' is not a valid floating point digit.\x1b[0m\n", ch);
                }
                #endif
                free(string_input);
                return DBL_MAX;
            }
        }
        #ifdef _WIN32
        string_input[length++] = (char)ch;
        #else
        // 4. Insert character at cursor and redraw shifted tail cleanly
        memmove(string_input + cursor + 1, string_input + cursor, length - cursor);
        string_input[cursor++] = (char)ch;
        length++;

        if (is_tty) {
            fwrite(string_input + cursor - 1, 1, length - cursor + 1, stdout);
            if (length > cursor) {
                printf("\x1b[%zuD", length - cursor);
            }
            fflush(stdout);
        }
        #endif
    }

    #ifndef _WIN32
    if (is_tty) {
        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
        if (ch == '\n') {
            putchar('\n');
        }
    }
    #endif

    if (ch == EOF) {
        if (ferror(stdin)) {
            perror("\n\x1b[1;31mError reading stdin");
        } else {
            fprintf(stderr, "\n\x1b[1;33mProgram Exited.\n");
        }
        fprintf(stderr, "\x1b[0m");
        free(string_input);
        exit(1);
    }
    if (length == 0) {
        printf("\x1b[1;31mYou did not enter any digit. Enter a valid floating point number.\x1b[0m\n");
        #ifndef _WIN32
        if (is_tty) {
            tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
        }
        #endif
        free(string_input);
        return DBL_MAX;
    }
    if (length == 1 && (string_input[0] == '+' || string_input[0] == '-')) {
        printf("\x1b[1;31m%c is not a valid floating point digit.\x1b[0m\n", string_input[0]);
        free(string_input);
        #ifndef _WIN32
        if (is_tty) {
            tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
        }
        #endif
        return DBL_MAX;
    }
    string_input[length] = '\0';
    errno = 0;
    char *endptr;
    result = strtod(string_input, &endptr);
    if (endptr == string_input || *endptr != '\0') {
        printf("\x1b[1;31mInvalid floating point number.\x1b[0m\n");
        free(string_input);
        #ifndef _WIN32
        if (is_tty) {
            tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
        }
        #endif
        return DBL_MAX;
    }
    free(string_input);
    if (errno == ERANGE) {
        printf("\x1b[1;31mFloat Overflow. Please enter a valid floating point number between the range: (%e, %e).\x1b[0m\n", DBL_MIN, DBL_MAX);
        #ifndef _WIN32
        if (is_tty) {
            tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
        }
        #endif
        return DBL_MAX;
    }
    return result;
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

char *get_password(bool *valid_password, const char *prompt, ...) {
    *valid_password = true;
    size_t capacity = 1;
    char *string_input = NULL;
    size_t length = 0;
    size_t cursor = 0;

    va_list args;
    va_start(args, prompt);
    vprintf(prompt, args);
    va_end(args);
    fflush(stdout);

    #ifdef _WIN32
    HANDLE hout = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD out_mode = 0;
    if (GetConsoleMode(hout, &out_mode)) {
        SetConsoleMode(hout, out_mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
    #else
    struct termios oldt, newt;
    int is_tty = isatty(STDIN_FILENO);
    if (is_tty) {
        tcgetattr(STDIN_FILENO, &oldt);
        newt = oldt;
        newt.c_lflag &= ~(ICANON | ECHO | ISIG);
        tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    }
    #endif
    
    int ch;
    while ((ch = read_key()) != '\n' && ch != '\r' && ch != EOF) {
        #ifdef _WIN32
        if (ch == 8 || ch == 127) {                              /* backspace */
            if (cursor > 0) {
                memmove(string_input + cursor - 1, string_input + cursor, length - cursor);
                cursor--;
                length--;
                putchar('\b');                                   /* step back over the erased char */
                for (size_t i = cursor; i < length; i++) { putchar('*'); }  /* redraw shifted tail */
                putchar(' ');                                    /* erase the old last char */
                for (size_t i = length + 1; i > cursor; i--) { putchar('\b'); }
                fflush(stdout);
            }
            continue;
        }
        if (ch == 0 || ch == 0xE0) {                             /* arrow keys */
            int ext = read_key();
            if (ext == 0x4B && cursor > 0) {                     /* left */
                cursor--;
                putchar('\b');
            } else if (ext == 0x4D && cursor < length) {         /* right */
                putchar('*');                                    /* re-echo the mask char under the cursor */
                cursor++;
            }
            fflush(stdout);
            continue;
        }
        if (ch == 3 || ch == 26) {                               /* Ctrl+C / Ctrl+Z */
            ch = EOF;
            break;
        }
        if (ch < 32) {
            continue;
        }
        #else
        // 1. Handle Escape Sequences (Arrow keys, Delete, etc.)
        if (ch == '\x1b') {
            int c1 = read_key();
            if (c1 == '[') {
                int key = read_key();
                if (key < '@' || key > '~') {
                    while (key != EOF && (key < '@' || key > '~')) {
                        key = read_key();
                    }
                    continue;
                }
                if (key == 'C') { // Right Arrow
                    if (cursor < length) {
                        if (is_tty) {
                            printf("\x1b[1C");
                            fflush(stdout);
                        }
                        cursor++;
                    }
                    continue;
                }
                if (key == 'D') { // Left Arrow
                    if (cursor > 0) {
                        if (is_tty) {
                            printf("\x1b[1D");
                            fflush(stdout);
                        }
                        cursor--;
                    }
                    continue;
                }
                // Consume trailing '~' for keys like Delete (\x1b[3~)
                if (key >= '0' && key <= '9') {
                    read_key();
                }
            }
            continue;
        }

        // 2. Handle Backspace (ASCII 127 or 8)
        if (ch == 127 || ch == '\b') {
            if (cursor > 0) {
                memmove(string_input + cursor - 1, string_input + cursor, length - cursor);
                cursor--;
                length--;
                if (is_tty) {
                    printf("\x1b[1D");
                    for (size_t i = cursor; i < length; i++) { putchar('*'); }
                    putchar(' ');
                    printf("\x1b[%zuD", length - cursor + 1);
                    fflush(stdout);
                }
            }
            continue;
        }


        if (ch == 4 || ch == 3) {
            ch = EOF;
            break;
        } else if (ch < 32) {
            continue;
        }
        #endif

        if (length + 2 > capacity) {
            if (capacity > SIZE_MAX / 2) {
                free(string_input);
                #ifdef _WIN32
                {
                    HANDLE cin = GetStdHandle(STD_INPUT_HANDLE);
                    DWORD m = 0;
                    if (GetConsoleMode(cin, &m)) {
                        SetConsoleMode(cin, m | ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT | ENABLE_PROCESSED_INPUT);
                    }
                }
                #else
                if (is_tty) {
                    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                }
                #endif
                return NULL;
            }
            size_t new_capacity;
            if (capacity == 1)      new_capacity = 32;
            else                    new_capacity = capacity * 2;
            char *tmp = realloc(string_input, new_capacity);
            if (tmp == NULL) {
                fprintf(stderr, "\x1b[1;31mError: Memory allocation failed.\x1b[0m\n");
                free(string_input);
                while ((ch = read_key()) != '\n' && ch != '\r' && ch != EOF) {}
                #ifdef _WIN32
                {
                    HANDLE cin = GetStdHandle(STD_INPUT_HANDLE);
                    DWORD m = 0;
                    if (GetConsoleMode(cin, &m)) {
                        SetConsoleMode(cin, m | ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT | ENABLE_PROCESSED_INPUT);
                    }
                }
                #else
                if (is_tty) {
                    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                }
                #endif
                return NULL;
            }
            string_input = tmp;
            capacity = new_capacity;
        }

        // 4. Insert character at cursor and redraw shifted tail cleanly
        memmove(string_input + cursor + 1, string_input + cursor, length - cursor);
        string_input[cursor++] = (char)ch;
        length++;
        #ifdef _WIN32
        putchar('*');                                            /* echo the new char as a mask */
        for (size_t i = cursor; i < length; i++) { putchar('*'); }  /* redraw tail */
        for (size_t i = length; i > cursor; i--) { putchar('\b'); }
        fflush(stdout);
        #else
        if (is_tty) {
            putchar('*');
            for (size_t i = cursor; i < length; i++) { putchar('*'); }
            if (length > cursor) {
                printf("\x1b[%zuD", length - cursor);
            }
            fflush(stdout);
        }
        #endif
    }

    #ifdef _WIN32
    {
        HANDLE cin = GetStdHandle(STD_INPUT_HANDLE);
        DWORD m = 0;
        if (GetConsoleMode(cin, &m)) {
            SetConsoleMode(cin, m | ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT | ENABLE_PROCESSED_INPUT);
        }
    }
    if (ch == '\n' || ch == '\r') {
        putchar('\n');
    }
    #else
    if (is_tty) {
        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
        if (ch == '\n' || ch == '\r') {
            putchar('\n');
        }
    }
    #endif

    if (ch == EOF) {
        int code = 1;
        if (ferror(stdin)) {
            perror("\n\x1b[1;31mError reading stdin");
        } else {
            fprintf(stderr, "\n\x1b[1;33mProgram Exited.\n");
            code = 0;
        }
        fprintf(stderr, "\x1b[0m");
        fflush(stderr);
        free(string_input);
        exit(code);
    }

    if (string_input == NULL) {
        string_input = malloc(1);
        if (string_input == NULL) {
            fprintf(stderr, "\x1b[1;31mError: Memory allocation failed.\x1b[0m\n");
            return NULL;
        }
    }

    string_input[length] = '\0';

    if (length + 1 != capacity) {
        char *tmp = realloc(string_input, length + 1);
        if (tmp == NULL) {
            free(string_input);
            fprintf(stderr, "\x1b[1;31mError: Memory allocation failed.\x1b[0m\n");
            return NULL;
        }
        string_input = tmp;
    }
    if (!is_valid_password(string_input)) {
        free(string_input);
        *valid_password = false;
        return NULL;
    }
    if (!register_string(string_input)) {
        free(string_input);
        fprintf(stderr, "\x1b[1;31mError: Memory allocation failed or Memory allocation overflow.\x1b[0m\n");
        return NULL;
    }
    return string_input;
}

/* returns true when the record data ends exactly at end-of-file */
static bool file_size_consistent(FILE *file) {
    long long records_end = ftell_64bit(file);
    if (records_end == -1L || fseek_64bit(file, 0, SEEK_END) != 0) {
        return false;
    }
    return ftell_64bit(file) == records_end;
}

// Skips one '\0'-terminated string. Returns false on EOF/error.
static bool skip_string(FILE *file) {
    long long start = ftell_64bit(file);
    if (start < 0) {return false;}
    int ch;
    while ((ch = fgetc(file)) != EOF) {
        if (ch == '\0') {
            long long end = ftell_64bit(file);
            if (end < 0 || (end - start) > (long)(MAX_PROFILE_FIELD_LENGTH + 1)) {return false;}
            return true;
        }
    }
    return false;
}


/* 
Reads one '\0'-terminated string into a heap buffer and registers it 
for cleanup at exit. Returns NULL on failure (nothing is leaked). 
*/
static char *read_string(FILE *file) {
    size_t length = 0;
    char buf[MAX_PROFILE_FIELD_LENGTH + 2];
    long long start = ftell_64bit(file);
    if (start < 0) {
		return NULL;
	}
    int ch;
    while ((ch = fgetc(file)) != '\0') {
        if (ch == EOF || length > MAX_PROFILE_FIELD_LENGTH) { return NULL; }
        buf[length++] = (char)ch;
    }
    buf[length] = '\0';
    char *string = malloc(length + 1);
    if (string == NULL) {return NULL;}
    strcpy(string, buf);
    if (strlen(string) > (long)(MAX_PROFILE_FIELD_LENGTH) || !register_string(string)) { 
        free(string); 
        return NULL; 
    }
    return string;
}



/*full match. return true on match, false on not match. return false on malloc fail*/
bool to_lower_strcmp(const char *stra, const char *strb) {
    unsigned char ca = 1;
    unsigned char cb = 1;
    while (ca != '\0') {
        ca = (unsigned char)*stra++;
        cb = (unsigned char)*strb++;

        ca = (unsigned char)tolower(ca);
        cb = (unsigned char)tolower(cb);

        if (ca != cb) {
            return false;
        }
    }
    return true;
}

/*match up to MaxCount. return true on match, false on not match. return false on malloc fail*/
bool to_lower_strncmp(const char *stra, const char *strb, const size_t MaxCount) {
    size_t limit = MaxCount;
    unsigned char ca = 1;
    unsigned char cb = 1;
    while ((limit--) != 0 && ca != '\0') {
        ca = (unsigned char)*stra++;
        cb = (unsigned char)*strb++;

        ca = (unsigned char)tolower(ca);
        cb = (unsigned char)tolower(cb);

        if (ca != cb) {
            return false;
        }
    }
    return true;
}

date_t get_current_date(date_t *today) {
    time_t now = time(NULL);
    struct tm local = {0};
    bool existing_date = (today->day != 0 && today->month != 0 && today->year != 0);
    #ifdef _WIN32
    if (localtime_s(&local, &now) != 0) {
        if (existing_date) {
            return *today;
        } else {
            fprintf(stderr, "\x1b[1;31mYour system clock is wrecked, fix it moron.");
            exit(1);
        }
    }
    #else
    if (now == (time_t)-1 || (localtime_r(&now, &local) == NULL)) {
        if (existing_date) {
            return *today;
        } else {
            fprintf(stderr, "\x1b[1;31mYour system clock is wrecked, fix it moron.");
            exit(1);
        }
    } 
    #endif
    today->day   = (uint8_t)local.tm_mday;
    today->month = (uint8_t)(local.tm_mon + 1);
    today->year  = (uint16_t)(local.tm_year + 1900);
    return (*today);
}


static const uint8_t days_in_month[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
static const char *month_name_variations[2][12] = {
    {"jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec"},
    {"january", "febuary", "march", "april", "may", "june", "july", "august", "september", "october", "november", "december"}
};

bool is_leap_yr(const uint16_t year) {
    if ((year % 4 == 0) && (year % 100 != 0 || year % 400 == 0)) {
        return true;
    }
    return false;
}

static date_t current_date = {0};

#define filtertag 0
#define modiftag  1

bool is_date_valid(const date_t date, uint8_t tag) {
    if (tag == filtertag && date.year == UINT16_MAX && date.month == UINT8_MAX && date.day == UINT8_MAX) {
        return false;
    }
    date_t current = get_current_date(&current_date);
    if (date.year == current.year && (date.month > current.month || (date.month == current.month && date.day > current.day))) {
        return false;
    }
    if ((date.year == 0 && tag != filtertag) || date.year > current.year || date.month > 12 || (date.month == 0 && tag != filtertag) || (date.day == 0 && tag != filtertag) || (date.month != 0 && date.day > (days_in_month[date.month - 1] + (uint8_t)((date.month == 2) && is_leap_yr(date.year)))) ) {
        return false;
    }
    return true;
}

int get_age(const date_t birth_date) {
    date_t current = get_current_date(&current_date);
    bool birthday_passed = (current.month > birth_date.month || (current.month == birth_date.month && current.day >= birth_date.day));
    if (birth_date.month == 2 && birth_date.day == 29 && current.month == 2 && current.day == 28 && !is_leap_yr(current.year)) {
        birthday_passed = true;
    }
    int age = (int)(current.year - birth_date.year - (!birthday_passed));
    return age;
}

#define DD_MM_YYYY 0
#define MM_DD_YYYY 1
#define YYYY_DD_MM 2
#define YYYY_MM_DD 3
#define DD_mon_YYYY 4
#define Mon_DD_YYYY 5


date_t parse_date(char *string, char seperator, uint8_t format, uint8_t tag) {
    char comp[3][11] = {0};
    int8_t i = 0, k = 0;
    for (char *p = string; *p != '\0'; p++) {
        if (i > 2 || k > ((int8_t)sizeof(comp[i]) - 2)) {
            return ((tag == filtertag) ? (date_t){.day = UINT8_MAX, .month = UINT8_MAX, .year = UINT16_MAX} : (date_t){0});
        }
        if ((*p) == seperator) {
            if (i == 1 && k > 0 && comp[i][k-1] == ',') {
                k--;
            }
            comp[i++][k] = '\0';
            k = 0; 
            continue;
        }
        comp[i][k++] = (*p);
    }
    date_t parsed = {0};
    if (format == 5 || format == 4) {
        for (int8_t k = 0; k < 24; k++) {
            if (to_lower_strcmp(comp[5 - format], month_name_variations[k / 12][k % 12])) {
                parsed.month = (k % 12) + 1;
                break;
            }
        }
        long long day_parsed = 0LL;
        long long year_parsed = 0LL;
        if (parsed.month == 0 || !(is_p_int(comp[format - 4], 10) && is_p_int(comp[2], 10) && (day_parsed = strtoll(comp[format - 4], NULL, 10)) < 32 && (year_parsed = strtoll(comp[2], NULL, 10)) < 9999)) {
            return ((tag == filtertag) ? (date_t){.day = UINT8_MAX, .month = UINT8_MAX, .year = UINT16_MAX} : (date_t){0});
        }
        parsed.day = (uint8_t)day_parsed;
        parsed.year = (uint16_t)year_parsed;
    } else {
        long long day_parsed = 0LL;
        long long month_parsed = 0LL;
        long long year_parsed = 0LL;
        if (comp[(format % 2) + (format / 2)][0] == '\0' || comp[((format * 2) + 1) % 3][0] == '\0' || comp[((format / 2) + 2) % 3][0] == '\0' ||
            !is_p_int(comp[(format % 2) + (format / 2)], 10) || !is_p_int(comp[((format * 2) + 1) % 3], 10) || !is_p_int(comp[((format / 2) + 2) % 3], 10) ||
            (day_parsed = strtoll(comp[(format % 2) + (format / 2)], NULL, 10)) > 31LL || (month_parsed = strtoll(comp[((format * 2) + 1) % 3], NULL, 10)) > 12LL || (year_parsed = strtoll(comp[((format / 2) + 2) % 3], NULL, 10)) > (long long)UINT16_MAX) {
            return ((tag == filtertag) ? (date_t){.day = UINT8_MAX, .month = UINT8_MAX, .year = UINT16_MAX} : (date_t){0});
        }
        parsed.day =   (uint8_t)day_parsed;
        parsed.month = (uint8_t)month_parsed;
        parsed.year =  (uint16_t)year_parsed;
    }
    return parsed;
}

bool get_any_date(char *string, date_t *out_date, uint8_t tag) {
    for (int k = 0; k < 6; k++) {
        if (k < 4) {
            date_t given_date = parse_date(string, '-', k, tag);
            if (strchr(string, '-') != NULL && is_date_valid(given_date, tag)) {
                *out_date = given_date;
                return true;
            }
            given_date = parse_date(string, '/', k, tag);
            if (strchr(string, '/') != NULL && is_date_valid(given_date, tag)) {
                *out_date = given_date;
                return true;
            }
        } else {
            date_t given_date = parse_date(string, ' ', k, tag);
            if (is_date_valid(given_date, tag)) {
                *out_date = given_date;
                return true;
            }
        }
    }
    out_date->day = 0;
    out_date->month = 0;
    out_date->year = 0;
    return false;
}

/*returns -1 on file open error & -2 on element_count reading error, positive integer (exact count) on sucess*/
long long get_profile_count(const char *_filename) {
    if (lock_fp == NULL) {
        #ifdef _WIN32
        bool lock_held = (g_db_lock != INVALID_HANDLE_VALUE);
        #else
        bool lock_held = (g_db_lock >= 0);
        #endif        
        if (!lock_held) {
            acquire_exclusive_lock(_filename);
        }
        lock_fp = fopen_lock_file("r+b");
        if (lock_fp == NULL) {
            return -1;
        }
    }
    FILE *file = lock_fp;
    fseek_64bit(file, 0, SEEK_SET);
    uint32_t element_count;
    if (fread(&element_count, sizeof(element_count), 1, file) != 1) {
        return -2;
    }
    if (profile_hash_sequence != NULL) {
        long long file_size = 0;
        if (fseek_64bit(file, 0, SEEK_END) != 0 || (file_size = ftell_64bit(file)) == -1L) {
            return -2;
        }
        long long expected_size = (long long)(sizeof(element_count) + profile_hash_total_size);
        if (profile_hash_count != element_count || file_size != expected_size) {
            return -2;
        }
    }
    return (long long)element_count;
}

bool write_profile_data(const profile *_data, const size_t _elements) {
    if (_elements >= INT_MAX) {
        return false;
    }
    uint32_t records_added = 0;
    if (lock_fp == NULL) {
        lock_fp = fopen_lock_file("r+b");
        if (lock_fp == NULL) {
            perror("\x1b[1;31mFile Creation/Open Error");
            fprintf(stderr, "\x1b[0m");
            return false;
        }
    }
    FILE *file = lock_fp;
    if (ftruncate_64bit(fileno(file), 0) != 0 || fseek_64bit(file, 0, SEEK_SET) != 0) {
        return false;
    }
    uint32_t elements = (uint32_t)_elements;
    if (fwrite(&elements, sizeof(elements), 1, file) != 1) {
        return false;
    }
    long long entry_start = sizeof(uint32_t);
    for (size_t i = 0; i < _elements; i++) { 
        if (ftell_64bit(file) != -1L) {
            entry_start = ftell_64bit(file);
        }

        size_t name_len = strlen(_data[i].name) + 1;
        size_t phone_len = strlen(_data[i].phone_no) + 1;
        size_t qual_len = strlen(_data[i].qualification) + 1;
        size_t job_len = strlen(_data[i].job_role) + 1;

        size_t w1 = fwrite(_data[i].name, 1, name_len, file);
        size_t w2 = fwrite(_data[i].phone_no, 1, phone_len, file);
        size_t w3 = fwrite(_data[i].qualification, 1, qual_len, file);
        size_t w4 = fwrite(_data[i].job_role, 1, job_len, file);


        bool data_entered = (
            w1 == name_len && w2 == phone_len &&
            w3 == qual_len && w4 == job_len &&
            fwrite(&_data[i].birthdate, sizeof(date_t), 1, file) == 1 &&
            fwrite(&_data[i].gender, sizeof(_data[i].gender), 1, file) == 1
        );
        
        if (!data_entered) {
            fflush(file);
            if (ftruncate_64bit(fileno(file), entry_start) != 0) {
                fprintf(stderr, "\x1b[1;31mFailed to restore previous state / rollback partial records.\x1b[0m");
            }
            fprintf(stderr, "\x1b[1;31m Failed to write profile [%zu], Total records written are %zu.\x1b[0m\n", i, (size_t)records_added);
            fseek_64bit(file, 0, SEEK_SET);
            if (fwrite(&records_added, sizeof(records_added), 1, file) != 1) {
                fprintf(stderr, "\x1b[1;31mUnknown Error while writing records.\x1b[0m\n");
                exit(1);
            }
            return false;
        }
        records_added++;
    }
    return (fflush(file) != EOF);
}

/*
bool write_const_profile_data(const char *filename, const profile *_data, size_t _data_size) {
    profile *to_write = calloc(_data_size, sizeof(profile));
    if (to_write == NULL) {
        fprintf(stderr, "\x1b[1;31mMemory allocation failed.\x1b[0m\n");
        return false;
    }
    int p = 0;
    for (size_t i = 0; i < _data_size && p < 10; i++) {
        if (to_write[i].age != _data[i].age) {
            to_write[i].age = _data[i].age;
        }
        if (to_write[i].gender != _data[i].gender) {
            to_write[i].gender = _data[i].gender;
        }
        if (to_write[i].name == NULL || strcmp(to_write[i].name, _data[i].name) != 0) {
            if ((to_write[i].name = realloc(to_write[i].name, strlen(_data[i].name) + 1)) == NULL) {
                i--; p++;
                printf("\x1b[1;33m[Profile %zu] Retrying buffer copy... \x1b[1;31m(name copy failed %d times)\x1b[0m.\n", i+1, p);
                continue;
                }
            to_write[i].name = strcpy(to_write[i].name, _data[i].name);
        }
        if (to_write[i].phone_no == NULL || strcmp(to_write[i].phone_no, _data[i].phone_no) != 0) {
            if ((to_write[i].phone_no = realloc(to_write[i].phone_no, strlen(_data[i].phone_no) + 1)) == NULL) {
                i--; p++;
                printf("\x1b[1;33m[Profile %zu] Retrying buffer copy... \x1b[1;31m(number copy failed %d times)\x1b[0m.\n", i+1, p);
                continue;
                }
            to_write[i].phone_no = strcpy(to_write[i].phone_no, _data[i].phone_no);
        }
        if (to_write[i].qualification == NULL || strcmp(to_write[i].qualification, _data[i].qualification) != 0) {
            if ((to_write[i].qualification = realloc(to_write[i].qualification, strlen(_data[i].qualification) + 1)) == NULL) {
                i--; p++;
                printf("\x1b[1;33m[Profile %zu] Retrying buffer copy... \x1b[1;31m(qualification copy failed %d times).\x1b[0m\n", i+1, p);
                continue;
                }
            to_write[i].qualification = strcpy(to_write[i].qualification, _data[i].qualification);
        }
        if (to_write[i].job_role == NULL || strcmp(to_write[i].job_role, _data[i].job_role) != 0) {
            if ((to_write[i].job_role = realloc(to_write[i].job_role, strlen(_data[i].job_role) + 1)) == NULL) {
                i--; p++;
                printf("\x1b[1;33m[Profile %zu] Retrying buffer copy... \x1b[1;31m(job copy failed %d times).\x1b[0m\n", i+1, p);
                continue;
                }
            to_write[i].job_role = strcpy(to_write[i].job_role, _data[i].job_role);
        }
    }
    bool return_val = true;
    if (p < 10 && !write_profile_data(filename, to_write, _data_size)) {
        fprintf(stderr, "\x1b[1;31mFailed to write to file.\x1b[0m \n");
        return_val = false;
    } else if (p == 10) {
        fprintf(stderr, "\x1b[1;31mFailed to write to profile.\x1b[0m \n");
        return_val = false;
    }
    for (size_t i = 0; i < _data_size; i++) {
        free(to_write[i].name);
        free(to_write[i].phone_no);
        free(to_write[i].qualification);
        free(to_write[i].job_role);
        to_write[i].name = NULL;
        to_write[i].phone_no = NULL;
        to_write[i].qualification = NULL;
        to_write[i].job_role = NULL;
    }
    free(to_write);
    to_write = NULL;
    return return_val;
}
*/


bool append_profile_data(const profile *_data, const size_t _elements) {
    if (lock_fp == NULL) {
        lock_fp = fopen_lock_file("r+b");
        if (lock_fp == NULL) {
            return false;
        }
    }
    FILE *file = lock_fp;
    fseek_64bit(file, 0, SEEK_SET);
    uint32_t old_elements;
    size_t count_read = fread(&old_elements, sizeof(old_elements), 1, file);
    if (count_read != 1 || old_elements >= (uint32_t)INT_MAX || _elements >= (size_t)INT_MAX - (size_t)old_elements) {
        return false;
    }
    if (fseek_64bit(file, 0, SEEK_END) != 0) {
        return false;
    }
    long long append_start;
    if ((append_start = ftell_64bit(file)) == -1L) {
        return false;
    }
    if (profile_hash_sequence != NULL && old_elements != (uint32_t)profile_hash_count) {
        release_previous_hash();
    }
    for (size_t i = 0; i < _elements; i++) {

        if (profile_hash_sequence != NULL && !add_hash_entry(profile_hash(_data[i]))) {
            release_previous_hash();
        }

        size_t name_len = strlen(_data[i].name) + 1;
        size_t phone_len = strlen(_data[i].phone_no) + 1;
        size_t qual_len = strlen(_data[i].qualification) + 1;
        size_t job_len = strlen(_data[i].job_role) + 1;
        
        size_t w1 = fwrite(_data[i].name, 1, name_len, file);
        size_t w2 = fwrite(_data[i].phone_no, 1, phone_len, file);
        size_t w3 = fwrite(_data[i].qualification, 1, qual_len, file);
        size_t w4 = fwrite(_data[i].job_role, 1, job_len, file);
		
        bool data_entered = (
            w1 == name_len && w2 == phone_len &&
            w3 == qual_len && w4 == job_len &&
            fwrite(&_data[i].birthdate, sizeof(date_t), 1, file) == 1 &&
            fwrite(&_data[i].gender, sizeof(_data[i].gender), 1, file) == 1 &&
            fflush(file) != EOF
        );
        
        if (!data_entered) {
            fflush(file);
            if (ftruncate_64bit(fileno(file), append_start) != 0) {
                release_previous_hash();
                fprintf(stderr, "\x1b[1;31mFailed to restore previous state / roll back partial records.\x1b[0m\n");
            }
            if (profile_hash_sequence != NULL) {
                while (profile_hash_count > old_elements) {
                    if (!rm_hash_entry(profile_hash_count - 1)) {
                        release_previous_hash();
                        break;
                    }
                }
                
            }
            return false;
        }
    }

    uint32_t new_elements = old_elements + (uint32_t)_elements;

    if (fflush(file) == EOF || fseek_64bit(file, 0, SEEK_SET) != 0 ||
        fwrite(&new_elements, sizeof(new_elements), 1, file) != 1) {
        
        clearerr(file);

        if (fseek_64bit(file, 0, SEEK_SET) == 0) {
            if (fwrite(&old_elements, sizeof(old_elements), 1, file) != 1) {
                fprintf(stderr, "\x1b[1;31mUnknown Error while appending records.\x1b[0m\n");
                exit(1);
            }
            fflush(file);
        }

        if (ftruncate_64bit(fileno(file), append_start) != 0) {
            release_previous_hash();
            fprintf(stderr, "\x1b[1;31mFailed to roll back appended records. File is corrupted.\x1b[0m\n");
        }
        if (profile_hash_sequence != NULL) {
            while (profile_hash_count > old_elements) {
                if (!rm_hash_entry(profile_hash_count - 1)) {
                    release_previous_hash();
                    break;
                }
            }
        }
        return false;
    }
    if (fflush(file) == EOF) {
        perror("Failed to write to database");
        exit(1);
    }
    return true;
}

profile *retrieve_profile_data(const char *_filename, const size_t _range_from, const size_t _range_to) {
    if (lock_fp == NULL) {
        lock_fp = fopen_lock_file("r+b");
    }
    FILE *file = lock_fp;
    if (file == NULL) {
        fprintf(stderr, "\x1b[1;31mFailed to open: %s, check if file exists at all.\x1b[0m\n", _filename);
        exit(1);
    }
    fseek_64bit(file, 0, SEEK_SET);
    uint32_t curr_elements;
    size_t readable;
    readable = fread(&curr_elements, sizeof(curr_elements), 1, file);
    if (readable != 1 || _range_from > _range_to || _range_to > (size_t)curr_elements) {
        if (readable != 1) {
            fprintf(stderr, "\x1b[1;31mFailed to read file: %s due to file corruption. \x1b[0m", _filename);
        } else if (_range_to > curr_elements) {
            fprintf(stderr, "\x1b[1;31mUpper limit: %zu exceeds the number of records in the dataset: '%zu'. \x1b[0m", _range_to, (size_t)curr_elements);
        }
        if (_range_from > _range_to)    {fprintf(stderr, "\x1b[1;31mInvalid range (%zu, %zu). \x1b[0m", _range_from, _range_to);}
        fprintf(stderr, "\n");
        exit(1);
    }

    size_t req_mem = _range_to - _range_from;
    if (req_mem == 0) {
        return NULL;
    } else if (req_mem > SIZE_MAX / sizeof(profile)) {
        fprintf(stderr, "\x1b[1;31mError: Memory allocation overflow.\x1b[0m\n");
        exit(1);
    }
    bool registered = true;
    profile *array = calloc(req_mem, sizeof(profile));
    /*yeh ek jugar hy. 
    *faida: frees at program exit automatically.
    *nuqsan: ints get stored as char bytes*/
    if (array == NULL || !(registered = register_string((char *)array))) {
        if (!registered) {
            free(array);
        }
        fprintf(stderr, "\x1b[1;31mError: Memory allocation failed.\x1b[0m\n");
        exit(1);
    }

    for (size_t i = 0; i < _range_to; i++) {
        bool read_ok;
        if (i < _range_from) {
            read_ok = (skip_string(file) && skip_string(file) && skip_string(file) && skip_string(file) &&
                       (fseek_64bit(file, (long)(sizeof(date_t) + sizeof(unsigned char)), SEEK_CUR) == 0));
        } else {
            profile *ls = &array[i - _range_from];
            ls->name          = read_string(file);
            ls->phone_no      = read_string(file);
            ls->qualification = read_string(file);
            ls->job_role      = read_string(file);
			long long dob_pos = ftell_64bit(file);
            read_ok = ((dob_pos > -1) && ls->name != NULL && ls->phone_no != NULL && ls->qualification != NULL && ls->job_role != NULL && 
					   fread(&ls->birthdate, sizeof(date_t), 1, file) == 1 && fread(&ls->gender, sizeof(unsigned char), 1, file) == 1);

        }

        if (!read_ok) {
            fprintf(stderr, "\x1b[1;31mError: Failed reading profile %zu.\x1b[0m \n", i);
            exit(1);
        }
    }
    return array;
}


bool exists_profile_data(const profile reference, const char *_filename, bool *readable, int *record_index, const int ignore) {
    prf_val ref_hash = profile_hash(reference);
    *record_index = -1;
    if (lock_fp == NULL) {
        lock_fp = fopen_lock_file("r+b");
        if (lock_fp == NULL) {
            fprintf(stderr, "\x1b[1;31mFailed to open: %s, check if file exists at all.\x1b[0m\n", _filename);
            *readable = false;
            return false;
        }
    }
    FILE *file = lock_fp;
    fseek_64bit(file, 0, SEEK_SET);
    uint32_t curr_elements;
    *record_index = -2;
    if (fread(&curr_elements, sizeof(curr_elements), 1, file) != 1) {
        fprintf(stderr, "\x1b[1;31mFailed to read file: %s due to file corruption.\x1b[0m\n", _filename);
        *readable = false;
        return false;
    }
    *record_index = -3;
    bool matched = false;
    if (profile_hash_count != curr_elements) {
        release_previous_hash();
    }
    bool hash_registered = (profile_hash_sequence != NULL);
    size_t first_pos = 0;
    long long init_offset = 0;
    if (hash_registered) {
        bool no_hash = true;
        for (size_t i = 0; i < profile_hash_count; i++) {
            if (ref_hash.hash == profile_hash_sequence[i].hash && ref_hash.size == profile_hash_sequence[i].size) {
                if (no_hash && i != (size_t)ignore) {
                    no_hash = false;
                    first_pos = i;
                    break;
                }
            }
            if (no_hash) {
                init_offset += (long long)profile_hash_sequence[i].size;
            }
        }
        if (no_hash) {
            return false;
        }
    }
    if (fseek_64bit(file, init_offset, SEEK_CUR) != 0) {
        fprintf(stderr, "\x1b[1;31mError: Failed skipping records upto [%zu].\x1b[0m\n", first_pos);
        *readable = false;
        return false;
    }
    for (size_t i = first_pos; i < curr_elements; i++) {
        if (hash_registered && (i == (size_t)ignore || ref_hash.hash != profile_hash_sequence[i].hash || ref_hash.size != profile_hash_sequence[i].size)) {

            if (fseek_64bit(file, profile_hash_sequence[i].size, SEEK_CUR) != 0) {
                fprintf(stderr, "\x1b[1;31mError: Failed skipping record [%zu].\x1b[0m\n", i);
                *readable = false;
                break;
            }

            continue;
        }
        bool read_ok;
        profile ls = {NULL, NULL, NULL, NULL, {0}, 0};
        ls.name          = read_string(file);
        ls.phone_no      = read_string(file);
        ls.qualification = read_string(file);
        ls.job_role      = read_string(file);
		long long dob_pos = ftell_64bit(file);
        read_ok = (ls.name != NULL && ls.phone_no != NULL && ls.qualification != NULL && 
                   ls.job_role != NULL && fread(&ls.birthdate, sizeof(date_t), 1, file) == 1 && 
                   (dob_pos > -1) && fread(&ls.gender, sizeof(unsigned char), 1, file) == 1);
        
        if (!read_ok) {
            release_string(ls.name);
            release_string(ls.phone_no);
            release_string(ls.qualification);
            release_string(ls.job_role);
            fprintf(stderr, "\x1b[1;31mError: Failed reading record [%zu].\x1b[0m \n", i);
            *readable = false;
            break;
        }

        *readable = true;

        if (!hash_registered && !add_hash_entry(profile_hash(ls))) {
            release_previous_hash();
            fprintf(stderr, "\x1b[1;31mUnknown Error: Failed to hash record [%zu] to memory.\x1b[0m \n", i);
            release_string(ls.name);
            release_string(ls.phone_no);
            release_string(ls.qualification);
            release_string(ls.job_role);
            *readable = false;
            break;
        }

        if (!matched && ignore != (int)i && to_lower_strcmp(ls.name, reference.name) && to_lower_strcmp(ls.qualification, reference.qualification) && 
            to_lower_strcmp(ls.job_role, reference.job_role) && to_lower_strcmp(ls.phone_no, reference.phone_no) && ls.birthdate.day == reference.birthdate.day && 
            ls.birthdate.month == reference.birthdate.month && ls.birthdate.year == reference.birthdate.year && ls.gender == reference.gender) 
        {
            matched = true;
            *record_index = (int)i;
        }
        release_string(ls.name);
        release_string(ls.phone_no);
        release_string(ls.qualification);
        release_string(ls.job_role);
        if (matched && hash_registered) {
            break;
        }
        
    }
    return matched;
}

/*
err codes:
if (file_perserved) -->   // Records: perserved || successfully modified
else                -->   // Original File Corruption/Deletion Error
*/
bool delete_profile_data(const char *_filename, bool *file_perserved, const int *record_set, const int record_elements) {
    if (record_elements <= 0) {
        fprintf(stderr, "\x1b[1;31mInvalid argument - range_elements must be greater than zero: \x1b[1;33mdelete_profile_data(const char *_filename, bool *file_perserved, const int *record_set, \x1b[1;31mconst int record_elements\x1b[1;33m)\x1b[0m\n");
        *file_perserved = true;
        return false;
    }
    uint32_t deletion_size = (uint32_t)record_elements;
    char *_tmpname = malloc(strlen(_filename)+3);
    char alt_tmpname[] = "__tmp__.tmpbin3";
    bool originaltmp = false;
    if (_tmpname != NULL) {
        originaltmp = true;
        size_t stem_length = strlen(_filename) - 6;
        memcpy(_tmpname, _filename, stem_length);
        _tmpname[stem_length] = '\0';
        strcat(_tmpname, ".tmpbin3");
    } else {
        _tmpname = alt_tmpname;
    }
    if (lock_fp == NULL) {
        lock_fp = fopen_lock_file("r+b");
    }
    FILE *file = lock_fp;
    FILE *tmpfile = fopen(_tmpname, "w+b");

    if (file == NULL || tmpfile == NULL) {
        fprintf(stderr, "\x1b[1;31m");
        if (file == NULL) {
            fprintf(stderr, "Failed to open the lock file, check if file exists at all. ");
        } 
        if (tmpfile == NULL) {
            fprintf(stderr, "Failed to create tmp: %s, for writing records. ", _tmpname);
        } else {
            fclose(tmpfile);
            remove(_tmpname);
        }
        fprintf(stderr, "\x1b[0m\n");
        *file_perserved = true;
        if (originaltmp) {free(_tmpname);}
        return false;
    }
    fseek_64bit(file, 0, SEEK_SET);
    uint32_t curr_elements;
    uint32_t new_elements;
    if (fread(&curr_elements, sizeof(curr_elements), 1, file) != 1) {
        fclose(tmpfile);
        remove(_tmpname);
        if (originaltmp) {free(_tmpname);}
        fprintf(stderr, "\x1b[1;31mFailed to read/write file: %s due to file corruption.\x1b[0m\n", _filename);
        *file_perserved = false;
        return false;
    }
    if (curr_elements < deletion_size) {
        fclose(tmpfile);
        remove(_tmpname);
        if (originaltmp) {free(_tmpname);}
        fprintf(stderr, "\x1b[1;31mInvalid argument - the given number of records %d for deletion exceed the record count %zu in file: %s.\x1b[0m\n", record_elements, (size_t)curr_elements, _filename);
        *file_perserved = true;
        return false;
    }
    new_elements = curr_elements - deletion_size;
    if (profile_hash_count != curr_elements) {
        release_previous_hash();
    }
    if (fwrite(&new_elements, sizeof(new_elements), 1, tmpfile) != 1 || fflush(tmpfile) == EOF) {
        fclose(tmpfile);
        remove(_tmpname);
        if (originaltmp) {free(_tmpname);}
        fprintf(stderr, "\x1b[1;31mFailed to read/write file: %s due to unknown error.\x1b[0m\n", _filename);
        *file_perserved = true;
        return false;
    }
    bool all_processed = true;
    if (new_elements == 0) {
        release_previous_hash();
        goto file_swap;
    }
    profile ls = {NULL, NULL, NULL, NULL, {0}, 0};
    int shift_index = 0;
    for (size_t i = 0; i < curr_elements; i++) {
        bool read_ok = false;
        release_string(ls.name);            ls.name = NULL;
        release_string(ls.phone_no);        ls.phone_no = NULL;
        release_string(ls.qualification);   ls.qualification = NULL;
        release_string(ls.job_role);        ls.job_role = NULL;
        ls.birthdate = (date_t){0};
        ls.name          = read_string(file);
        ls.phone_no      = read_string(file);
        ls.qualification = read_string(file);
        ls.job_role      = read_string(file);
		long long dob_pos = ftell_64bit(file);
        read_ok = (ls.name != NULL && ls.phone_no != NULL && ls.qualification != NULL && 
                   ls.job_role != NULL && fread(&ls.birthdate, sizeof(date_t), 1, file) == 1 && 
                   (dob_pos > -1) && fread(&ls.gender, sizeof(unsigned char), 1, file) == 1);

        if (shift_index < record_elements) {
            if (i == (size_t)record_set[shift_index]) {
                if (profile_hash_sequence != NULL && !rm_hash_entry(i - (size_t)shift_index)) {
                    release_previous_hash();
                }
                shift_index++;
                continue;
            }
        }
        if (read_ok) {
            size_t name_len = strlen(ls.name) + 1;
            size_t phone_len = strlen(ls.phone_no) + 1;
            size_t qual_len = strlen(ls.qualification) + 1;
            size_t job_len = strlen(ls.job_role) + 1;
            *file_perserved = true;
			
            size_t w1 = fwrite(ls.name, 1, name_len, tmpfile);
            size_t w2 = fwrite(ls.phone_no, 1, phone_len, tmpfile);
            size_t w3 = fwrite(ls.qualification, 1, qual_len, tmpfile);
            size_t w4 = fwrite(ls.job_role, 1, job_len, tmpfile);

            bool data_entered = (
                w1 == name_len && w2 == phone_len &&
                w3 == qual_len && w4 == job_len &&
                fwrite(&ls.birthdate, sizeof(date_t), 1, tmpfile) == 1 &&
                fwrite(&ls.gender, sizeof(ls.gender), 1, tmpfile) == 1 &&
                fflush(tmpfile) != EOF
            );

            
            if (!data_entered) {
                fprintf(stderr, "\x1b[1;31mFailed to delete records.\x1b[0m\n");
                all_processed = false;
                release_previous_hash();
                break;
            }
        } else {
            fprintf(stderr, "\x1b[1;31mError: Failed reading profile %zu.\x1b[0m \n", i);
            release_previous_hash();
            *file_perserved = false;
            all_processed = false;
            break;
        }
    }
    if (all_processed && !file_size_consistent(file)) {
        fprintf(stderr, "\x1b[1;31mError: File '%s' has trailing data or a mismatched record count.\x1b[0m\n", _filename);
        release_previous_hash();
        *file_perserved = false;
        all_processed = false;
    }
    release_string(ls.name);
    release_string(ls.phone_no);
    release_string(ls.qualification);
    release_string(ls.job_role);
    file_swap:
    fflush(tmpfile);
    if (!all_processed) {
        fclose(tmpfile);
        remove(_tmpname);
        if (originaltmp) {free(_tmpname);}
        return false;
    }
    if (fseek_64bit(tmpfile, 0, SEEK_SET) != 0 || ftruncate_64bit(fileno(file), 0) != 0 || fseek_64bit(file, 0, SEEK_SET) != 0 || !copy_file(tmpfile, file)) {
        fclose(tmpfile);
        remove(_tmpname);
        if (originaltmp) {free(_tmpname);}
        fprintf(stderr, "\x1b[1;31mFailed to update the database.\x1b[1;33m Previous records persist.\x1b[0m\n");
        *file_perserved = true;
        return false;
    }
    fclose(tmpfile);
    remove(_tmpname);
    if (originaltmp) {free(_tmpname);}
    *file_perserved = true;
    return true;
}

bool overwrite_profile_data(const char *_filename, bool *file_perserved, const int index_o, profile *mod_flds) {
    if ((*mod_flds).birthdate.day != 0 || (*mod_flds).birthdate.month != 0 || (*mod_flds).birthdate.year != 0) {
        int new_age = get_age((*mod_flds).birthdate);
        if (!is_date_valid(mod_flds->birthdate, modiftag) || new_age < 16 || new_age > 150) {
            fprintf(stderr, "\x1b[1;31mYou cannot overwrite with an invalid date of birth: '-dob %d-%d-%d'. Enter a valid date of birth.\x1b[0m\n", mod_flds->birthdate.day, mod_flds->birthdate.month, mod_flds->birthdate.year);
            *file_perserved = true;
            return false;            
        }
    }
    if ((*mod_flds).name == NULL && (*mod_flds).phone_no == NULL && (*mod_flds).qualification == NULL && 
        (*mod_flds).job_role == NULL && (*mod_flds).birthdate.day == 0 && (*mod_flds).birthdate.month == 0 && (*mod_flds).birthdate.year == 0 && (*mod_flds).gender == 0) {
        *file_perserved = true;
        return true;
    }
    size_t file_len = strlen(_filename);
    char *_tmpname = malloc(file_len + 3);
    char alt_tmpname[] = "__tmp__.tmpbin3";
    bool originaltmp = false;
    if (_tmpname != NULL) {
        originaltmp = true;
        size_t stem_length = file_len - 6;
        memcpy(_tmpname, _filename, stem_length);
        _tmpname[stem_length] = '\0';
        strcat(_tmpname, ".tmpbin3");
    } else {
        _tmpname = alt_tmpname;
    }
    if (lock_fp == NULL) {
        lock_fp = fopen_lock_file("r+b");
    }
    FILE *file = lock_fp;
    FILE *tmpfile = fopen(_tmpname, "w+b");
    if (file == NULL || tmpfile == NULL) {
        fprintf(stderr, "\x1b[1;31m");
        if (file == NULL) {
            fprintf(stderr, "Failed to open lock file, check if file exists at all. ");

        } 
        if (tmpfile == NULL) {
            fprintf(stderr, "Failed to create tmp: %s, for writing records. ", _tmpname);
        } else {
            fclose(tmpfile);
            remove(_tmpname);
        }
        fprintf(stderr, "\x1b[0m\n");
        *file_perserved = true;
        if (originaltmp) {free(_tmpname);}
        return false;
    }
    fseek_64bit(file, 0, SEEK_SET);
    uint32_t curr_elements;
    if (fread(&curr_elements, sizeof(curr_elements), 1, file) != 1) {
        fclose(tmpfile);
        remove(_tmpname);
        if (originaltmp) {free(_tmpname);}
        fprintf(stderr, "\x1b[1;31mFailed to read/write file: %s due to file corruption.\x1b[0m\n", _filename);
        *file_perserved = false;
        return false;
    }
    uint32_t count = curr_elements;
    if (count <= (uint32_t)index_o) {
        fclose(tmpfile);
        remove(_tmpname);
        if (originaltmp) {free(_tmpname);}
        fprintf(stderr, "\x1b[1;31mInvalid argument - the given index of record #%d for modification exceed the record count %zu in file: %s.\x1b[0m\n", index_o, (size_t)curr_elements, _filename);
        *file_perserved = true;
        return false;
    }
    if (profile_hash_count != count) {
        release_previous_hash();
    }
    if (fwrite(&curr_elements, sizeof(curr_elements), 1, tmpfile) != 1 || fflush(tmpfile) == EOF) {
        fclose(tmpfile);
        remove(_tmpname);
        if (originaltmp) {free(_tmpname);}
        fprintf(stderr, "\x1b[1;31mFailed to read/write file: %s due to unknown error.\x1b[0m\n", _filename);
        *file_perserved = true;
        return false;
    }
    bool all_processed = true;
    profile ls = {NULL, NULL, NULL, NULL, {0}, 0};
    bool change_hash = false;
    prf_val old_hash = {0,0};
    for (size_t i = 0; i < count; i++) {
        bool read_ok = false;
        release_string(ls.name);            ls.name = NULL;
        release_string(ls.phone_no);        ls.phone_no = NULL;
        release_string(ls.qualification);   ls.qualification = NULL;
        release_string(ls.job_role);        ls.job_role = NULL;
        ls.birthdate = (date_t){0};
        ls.name          = read_string(file);
        ls.phone_no      = read_string(file);
        ls.qualification = read_string(file);
        ls.job_role      = read_string(file);
		long long dob_pos = ftell_64bit(file);
        read_ok = (ls.name != NULL && ls.phone_no != NULL && ls.qualification != NULL && 
                   ls.job_role != NULL && fread(&ls.birthdate, sizeof(date_t), 1, file) == 1 && 
                   (dob_pos > -1) && fread(&ls.gender, sizeof(unsigned char), 1, file) == 1);

        if (read_ok) {
            if (i == (size_t)index_o) {
                if (profile_hash_sequence != NULL) {
                    old_hash = profile_hash(ls);
                    change_hash = true;
                }
                if (((*mod_flds).name == NULL || strcmp(ls.name, (*mod_flds).name) == 0) && 
                    ((*mod_flds).phone_no == NULL || strcmp(ls.phone_no, (*mod_flds).phone_no) == 0) && 
                    ((*mod_flds).qualification == NULL || strcmp(ls.qualification, (*mod_flds).qualification) == 0) && 
                    ((*mod_flds).job_role == NULL || strcmp(ls.job_role, (*mod_flds).job_role) == 0) && 
                    (((*mod_flds).birthdate.year == 0 && (*mod_flds).birthdate.month == 0 && (*mod_flds).birthdate.day == 0) || ((*mod_flds).birthdate.year == ls.birthdate.year && (*mod_flds).birthdate.month == ls.birthdate.month && (*mod_flds).birthdate.day == ls.birthdate.day)) &&
                    ((*mod_flds).gender == 0 || ls.gender == (*mod_flds).gender)) {
                    fclose(tmpfile);
                    remove(_tmpname);
                    if (originaltmp) {free(_tmpname);}
                    release_string(ls.name);            ls.name = NULL;
                    release_string(ls.phone_no);        ls.phone_no = NULL;
                    release_string(ls.qualification);   ls.qualification = NULL;
                    release_string(ls.job_role);        ls.job_role = NULL;
                    *file_perserved = true;
                    return true;
                }
                if ((*mod_flds).name != NULL && strcmp(ls.name, (*mod_flds).name) != 0) {
                    release_string(ls.name);
                    ls.name = (*mod_flds).name;
                    (*mod_flds).name = NULL;
                }
                if ((*mod_flds).phone_no != NULL && strcmp(ls.phone_no, (*mod_flds).phone_no) != 0) {
                    release_string(ls.phone_no);
                    ls.phone_no = (*mod_flds).phone_no;
                    (*mod_flds).phone_no = NULL;
                }
                if ((*mod_flds).qualification != NULL && strcmp(ls.qualification, (*mod_flds).qualification) != 0) {
                    release_string(ls.qualification);
                    ls.qualification = (*mod_flds).qualification;
                    (*mod_flds).qualification = NULL;
                }
                if ((*mod_flds).job_role != NULL && strcmp(ls.job_role, (*mod_flds).job_role) != 0) {
                    release_string(ls.job_role);
                    ls.job_role = (*mod_flds).job_role;
                    (*mod_flds).job_role = NULL;
                }
                if (((*mod_flds).birthdate.day != 0 || (*mod_flds).birthdate.month != 0 || (*mod_flds).birthdate.year != 0) && 
                    ((*mod_flds).birthdate.day != ls.birthdate.day || (*mod_flds).birthdate.month != ls.birthdate.month || (*mod_flds).birthdate.year != ls.birthdate.year)) {
                    ls.birthdate = (*mod_flds).birthdate;
                    (*mod_flds).birthdate = (date_t){0};
                }
                if ((*mod_flds).gender != 0 && ls.gender != (*mod_flds).gender) {
                    ls.gender = (*mod_flds).gender;
                    (*mod_flds).gender = 0;
                }
                if (change_hash)    {ow_hash_entry(profile_hash(ls), i);}
            }
			
            size_t name_len = strlen(ls.name) + 1;
            size_t phone_len = strlen(ls.phone_no) + 1;
            size_t qual_len = strlen(ls.qualification) + 1;
            size_t job_len = strlen(ls.job_role) + 1;
            *file_perserved = true;
			
            size_t w1 = fwrite(ls.name, 1, name_len, tmpfile);
            size_t w2 = fwrite(ls.phone_no, 1, phone_len, tmpfile);
            size_t w3 = fwrite(ls.qualification, 1, qual_len, tmpfile);
            size_t w4 = fwrite(ls.job_role, 1, job_len, tmpfile);

            bool data_entered = (
                w1 == name_len && w2 == phone_len &&
                w3 == qual_len && w4 == job_len &&
                fwrite(&ls.birthdate, sizeof(date_t), 1, tmpfile) == 1 &&
                fwrite(&ls.gender, sizeof(ls.gender), 1, tmpfile) == 1 &&
                fflush(tmpfile) != EOF
            );

            
            if (!data_entered) {
                fprintf(stderr, "\x1b[1;31mFailed to overwrite records.\x1b[0m\n");
                if (change_hash)    {ow_hash_entry(old_hash, index_o);}
                all_processed = false;
                break;
            }
        } else {
            fprintf(stderr, "\x1b[1;31mError: Failed reading profile %zu.\x1b[0m \n", i);
            release_previous_hash();
            *file_perserved = false;
            all_processed = false;
            break;
        }
    }
    if (all_processed && !file_size_consistent(file)) {
        fprintf(stderr, "\x1b[1;31mError: File '%s' has trailing data or a mismatched record count.\x1b[0m\n", _filename);
        release_previous_hash();
        *file_perserved = false;
        all_processed = false;
    }
    release_string(ls.name);
    release_string(ls.phone_no);
    release_string(ls.qualification);
    release_string(ls.job_role);
    fflush(tmpfile);
    if (!all_processed) {
        fclose(tmpfile);
        remove(_tmpname);
        if (originaltmp) {free(_tmpname);}
        return false;
    }
    if (fseek_64bit(tmpfile, 0, SEEK_SET) != 0 || ftruncate_64bit(fileno(file), 0) != 0 || fseek_64bit(file, 0, SEEK_SET) != 0 || !copy_file(tmpfile, file)) {
        fclose(tmpfile);
        remove(_tmpname);
        if (originaltmp) {free(_tmpname);}
        fprintf(stderr, "\x1b[1;31mFailed to update the database.\x1b[1;33m Previous records persist.\x1b[0m\n");
        *file_perserved = true;
        return false;
    }
    fclose(tmpfile);
    remove(_tmpname);
    if (originaltmp) {free(_tmpname);}
    *file_perserved = true;
    return true;
}

void free_string_array(char **str_array, int elements) {
    for (int i = 0; i < elements; i++) {
        free(str_array[i]);
        str_array[i] = NULL;
    }
    free(str_array);
    str_array = NULL;
}

void release_profile_data(profile **main_data, int current_size) {
    for (int i = current_size - 1; i >= 0; i--) {
        release_string((*main_data)[i].job_role);      (*main_data)[i].job_role = NULL;
        release_string((*main_data)[i].qualification); (*main_data)[i].qualification = NULL;
        release_string((*main_data)[i].phone_no);      (*main_data)[i].phone_no = NULL;
        release_string((*main_data)[i].name);          (*main_data)[i].name = NULL;
        (*main_data)[i].birthdate = (date_t){0};
        (*main_data)[i].gender = 0;
    }
    release_string((char *)(*main_data));
}


/*returns 'm', 'f', or 0 if str is not a valid gender*/
unsigned char parse_gender(const char *str) {
    if (to_lower_strcmp(str, "male") || to_lower_strcmp(str, "m")) {
        return 'm';
    }
    if (to_lower_strcmp(str, "female") || to_lower_strcmp(str, "f")) {
        return 'f';
    }
    return 0;
}

// /*display form of a stored gender ('m' or 'f')*/
// const char *gender_str(unsigned char gender) {
//     return (gender == 'm') ? "Male" : "Female";
// }

char **read_csv_row(FILE *csv, int *columns, bool *last_row) {
    *columns = 0;
    size_t arr_cap = 2, arr_len = 0;
    char **array = malloc(arr_cap * sizeof(*array));
    size_t capacity = 32, length = 0;
    char *string = malloc(capacity);
    if (string == NULL || array == NULL) {
        if (string != NULL)  {free(string);}
        else                 {free(array);}
        return NULL;
    }
    int ch;
    bool qoutes_open = false;
    bool qoutes_closed = false;
    while ((ch = fgetc(csv)) != EOF) {
        if (qoutes_open && ch == '"') {
            int next = fgetc(csv);
            if (next == '"') {
                ch = '"';
            } else {
                qoutes_open = false;
                qoutes_closed = true;

                if (next != EOF) {
                    ungetc(next, csv);
                }
                continue;
            }
        } else if (!qoutes_open && ch == '"') {
            if (qoutes_closed) {
                free(string);
                free_string_array(array, (int)arr_len);
                return NULL;
            }
            if (length == 0) {
                qoutes_open = true;
                continue;
            }
        }

        if (!qoutes_open && (ch == '\n' || ch == '\r')) {
            break;
        }

        if (qoutes_closed) {
            if (ch != ',') {
                free(string);
                free_string_array(array, (int)arr_len);
                return NULL;
            }
            qoutes_closed = false;
        }
        if (ch != ',' || qoutes_open) {
            if (length + 2 > capacity) {
                if (capacity > SIZE_MAX / 2) {
                    free(string);
                    free_string_array(array, (int)arr_len);
                    return NULL;
                }
                capacity *= 2;
                char *tmp = realloc(string, capacity);
                if (tmp == NULL) { 
                    free(string);
                    free_string_array(array, (int)arr_len);
                    return NULL; 
                }
                string = tmp;
            }
            string[length++] = (char)ch;
        } else {
            string[length] = '\0';
            if (capacity > length + 1) {
                char *tmp = realloc(string, length + 1);
                if (tmp == NULL) {
                    free(string);
                    free_string_array(array, (int)arr_len);
                    return NULL;
                }
                string = tmp;
            }
            if (arr_len + 2 > arr_cap) {
                if (arr_cap > SIZE_MAX / (2 * sizeof(*array))) {
                    free(string);
                    free_string_array(array, (int)arr_len);
                    return NULL;
                }
                arr_cap *= 2;
                char **tmp = realloc(array, arr_cap * sizeof(*array));
                if (tmp == NULL) {
                    free(string);
                    free_string_array(array, (int)arr_len);
                    return NULL;
                }
                array = tmp;
            }
            array[arr_len++] = string;
            string = NULL;
            capacity = 32; length = 0;
            string = malloc(capacity);
            if (string == NULL) {
                free_string_array(array, (int)arr_len);
                return NULL;
            }
        }
    }
    if (qoutes_open) {
        free(string);
        free_string_array(array, (int)arr_len);
        return NULL;
    }
    string[length] = '\0';
    if (capacity > length + 1) {
        char *tmp = realloc(string, length + 1);
        if (tmp == NULL) {
            free(string);
            free_string_array(array, (int)arr_len);
            return NULL;
        }
        string = tmp;
    }
    if (ch == EOF && length == 0 && arr_len == 0 && !qoutes_closed) { 
        free(string); 
        free_string_array(array, (int)arr_len);
        *last_row = true;
        return NULL; 
    } else if (ch == EOF) {
        *last_row = true;
    } else if (ch == '\n') {
        int next = fgetc(csv);
        if (next != EOF) {
            ungetc(next, csv);
        } else {
            *last_row = true;
        }
    }
    if (arr_len + 2 != arr_cap) {
        if (arr_cap > SIZE_MAX / (2 * sizeof(*array))) {
            free(string);
            free_string_array(array, (int)arr_len);
            return NULL;
        }
        arr_cap = arr_len + 2;
        char **tmp = realloc(array, arr_cap * sizeof(*array));
        if (tmp == NULL) {
            free(string);
            free_string_array(array, (int)arr_len);
            return NULL;
        }
        array = tmp;
    }
    array[arr_len++] = string;
    string = NULL;
    if (ch == '\r') {
        int ch2 = fgetc(csv);
        if (ch2 == '\n') {
            int ch3 = fgetc(csv);
            if (ch3 == EOF) {
                *last_row = true;
            } else {
                ungetc(ch3, csv);
            }
        } else if (ch2 != EOF) {
            ungetc(ch2, csv);
        } else {
            *last_row = true;
        }
    }
    *columns = (int)arr_len;
    return array;
}



void print_csv_field(FILE *file, const char *field) {
    if (field == NULL) {return;}

    bool quote = false;

    for (const char *p = field; *p; p++) {
        if (*p == ',' || *p == '"' || *p == '\r' || *p == '\n') {
            quote = true;
            break;
        }
    }

    if (quote) fputc('"', file);

    while (*field) {
        if (*field == '"' && quote) {
            fputc('"', file);
        }
        fputc(*field++, file);
    }

    if (quote) fputc('"', file);
}

/* 256 dashes — separator fill for printing at db table end. */
static const char sep_fill[] = "----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------";


/*
flags from {CSV, TXT}
*/
bool export_profile_data(const char *src_filename, const char *dst_filename, unsigned char flags, bool *src_file_ok, int *export_indexes, const int exp_count) {
    if (exp_count <= 0) {
        fprintf(stderr, "\x1b[1;31mInvalid argument - range_elements must be greater than zero: \x1b[1;33mexport_profile_data(const char *src_file, const char *dst_file, unsigned char flags, bool src_file_ok, int *export_indexes, \x1b[1;31mconst int exp_count\x1b[1;33m)\x1b[0m\n");
        *src_file_ok = true;
        return false;
    }
    if ((!(flags & TXT) && !(flags & CSV)) || ((flags & CSV) && (flags & TXT))) {
        fprintf(stderr, "\x1b[1;31mInvalid argument - flags can only be format: 'CSV', 'TXT' or '{format flag} | MAX_WIDTH': \x1b[1;33mexport_profile_data(const char *src_file, const char *dst_file, \x1b[1;31munsigned char flags\x1b[1;33m, bool src_file_ok, int *export_indexes, const int exp_count)\x1b[0m\n");
        *src_file_ok = true;
        return false;
    }
    uint32_t export_size = (uint32_t)exp_count;
    if (lock_fp == NULL) {
        lock_fp = fopen_lock_file("r+b");
        if (lock_fp == NULL) {
            fprintf(stderr, "\x1b[1;31mFailed to open the lock file.\x1b[0m\n");
            *src_file_ok = true;
            return false;
        }
    }
    FILE *srcfile = lock_fp;
    fseek_64bit(srcfile, 0, SEEK_SET);
    FILE *dstfile = fopen(dst_filename, "w");
    if (dstfile == NULL) {
        fprintf(stderr, "\x1b[1;31mFailed to create export file: \"%s\", for writing records. \x1b[0m\n", dst_filename);
        *src_file_ok = true;
        return false;
    }
    uint32_t curr_elements;
    if (fread(&curr_elements, sizeof(curr_elements), 1, srcfile) != 1) {
        fclose(dstfile);
        remove(dst_filename);
        fprintf(stderr, "\x1b[1;31mFailed to read/write file: %s due to file corruption.\x1b[0m\n", src_filename);
        *src_file_ok = false;
        return false;
    }
    if (curr_elements < export_size) {
        fclose(dstfile);
        remove(dst_filename);
        fprintf(stderr, "\x1b[1;31mInvalid argument - the given number of records %d for deletion exceed the record count %zu in file: %s.\x1b[0m\n", export_size, (size_t)curr_elements, src_filename);
        *src_file_ok = true;
        return false;
    }
    if (profile_hash_count != curr_elements) {
        release_previous_hash();
    }
    size_t first_pos = 0;
    long long init_offset = 0;
    if (profile_hash_sequence != NULL) {
        for (int i = 0; i < export_indexes[0]; i++) {
            init_offset += (long long)profile_hash_sequence[i].size;
        }
        first_pos = export_indexes[0];
    }
    long long starting_pos;
    if (fseek_64bit(srcfile, init_offset, SEEK_CUR) != 0 || (starting_pos = ftell_64bit(srcfile)) == -1L) {
        fprintf(stderr, "\x1b[1;31mError: Failed skipping records upto [%zu].\x1b[0m\n", first_pos);
        *src_file_ok = false;
        fclose(dstfile);
        return false;
    }
    profile ls = {NULL, NULL, NULL, NULL, {0}, 0};
    int k = 0;
    size_t max_index = (size_t)export_indexes[exp_count - 1] + 1;
    int column_length[] = {4,9,13,3,6,13,9};
    int index_len = (max_index > 0)? digit_len(max_index - 1, 10) : 1;
    long long date_gender_buf = (long long)(sizeof(date_t) + sizeof(unsigned char));
    if ((flags & TXT) && (flags & MAX_WIDTH)) {
        column_length[0] = (int)MAX_PROFILE_FIELD_LENGTH;
        column_length[1] = (int)MAX_PROFILE_FIELD_LENGTH;
        column_length[2] = 18;  // September 30, 2002
        column_length[5] = (int)MAX_PROFILE_FIELD_LENGTH;
        column_length[6] = (int)MAX_PROFILE_FIELD_LENGTH;
    } else if (flags & TXT) {
        for (size_t i = first_pos; i < max_index; i++) {
            bool read_ok;
            if (i != (size_t)export_indexes[k] && profile_hash_sequence != NULL) {
                if (fseek_64bit(srcfile, profile_hash_sequence[i].size, SEEK_CUR) != 0) {
                    fprintf(stderr, "\x1b[1;31mError: Failed skipping record [%zu].\x1b[0m\n", i);
                    *src_file_ok = false;
                    break;
                }
                continue;
            } else if (i != (size_t)export_indexes[k]) {
                read_ok = (skip_string(srcfile) && skip_string(srcfile) && skip_string(srcfile) && skip_string(srcfile) &&
                        (fseek_64bit(srcfile, date_gender_buf, SEEK_CUR) == 0));
                if (!read_ok) {
                    fprintf(stderr, "\x1b[1;31mError: Failed skipping record [%zu].\x1b[0m\n", i);
                    *src_file_ok = false;
                    break;
                }
                continue;
            }
            if (k == 0) {
                long long first_rec;
                if ((first_rec = ftell_64bit(srcfile)) == -1L) {
                    fprintf(stderr, "\x1b[1;31mError: Failed reading record [%zu].\x1b[0m\n", i);
                    *src_file_ok = false;
                    break;
                }
                starting_pos = first_rec;
            }
            ls.name          = read_string(srcfile);
            ls.phone_no      = read_string(srcfile);
            ls.qualification = read_string(srcfile);
            ls.job_role      = read_string(srcfile);
            read_ok = (ls.name != NULL && ls.phone_no != NULL && ls.qualification != NULL && ls.job_role != NULL && fread(&ls.birthdate, sizeof(date_t), 1, srcfile) == 1 && fseek_64bit(srcfile, sizeof(unsigned char), SEEK_CUR) == 0);

            if (read_ok) {
                size_t name_len  = strlen(ls.name);
                size_t phone_len = strlen(ls.phone_no);
                size_t qual_len  = strlen(ls.qualification);
                size_t job_len   = strlen(ls.job_role);
                char dob_str[19] = {0}; 
                snprintf(dob_str, sizeof(dob_str), "%s %hhu, %hu", month_name_variations[1][ls.birthdate.month - 1], ls.birthdate.day, ls.birthdate.year);
                size_t dob_len   = strlen(dob_str);

                column_length[0] =  ((size_t)column_length[0] < name_len) ?  (int)name_len  : column_length[0];
                column_length[1] = ((size_t)column_length[1] < phone_len) ?  (int)phone_len : column_length[1];
                column_length[2] =   ((size_t)column_length[2] < dob_len) ?  (int)dob_len   : column_length[2];
                column_length[5] =  ((size_t)column_length[5] < qual_len) ?  (int)qual_len  : column_length[5];
                column_length[6] =   ((size_t)column_length[6] < job_len) ?  (int)job_len   : column_length[6];

                release_string(ls.name); ls.name = NULL;
                release_string(ls.phone_no); ls.phone_no = NULL;
                release_string(ls.qualification); ls.qualification = NULL;
                release_string(ls.job_role); ls.job_role = NULL;
                k++;
                continue;
            } else {
                release_string(ls.name); ls.name = NULL;
                release_string(ls.phone_no); ls.phone_no = NULL;
                release_string(ls.qualification); ls.qualification = NULL;
                release_string(ls.job_role); ls.job_role = NULL;
                fprintf(stderr, "\x1b[1;31mError: Failed reading record [%zu].\x1b[0m\n", i);
                *src_file_ok = false;
                break;
            }
        }
        if (!(*src_file_ok) || k != exp_count) {
            fclose(dstfile);
            remove(dst_filename);
            return false;
        }
        k = 0;
        if (fseek_64bit(srcfile, starting_pos, SEEK_SET) != 0) {
            fprintf(stderr, "\x1b[1;31mPlain text export failed: Unable to access the source file \"%s\".\x1b[0m\n", src_filename);
            *src_file_ok = false;
            fclose(dstfile);
            remove(dst_filename);
            return false;
        }
        first_pos = (size_t)export_indexes[0];
    }
    for (size_t i = first_pos; i < max_index; i++) {
        bool read_ok;
        if (i != (size_t)export_indexes[k] && profile_hash_sequence != NULL) {
            if (fseek_64bit(srcfile, profile_hash_sequence[i].size, SEEK_CUR) != 0) {
                fprintf(stderr, "\x1b[1;31mError: Failed skipping record [%zu].\x1b[0m\n", i);
                *src_file_ok = false;
                break;
            }
            continue;
        } else if (i != (size_t)export_indexes[k]) {
            read_ok = (skip_string(srcfile) && skip_string(srcfile) && skip_string(srcfile) && skip_string(srcfile) &&
                       (fseek_64bit(srcfile, date_gender_buf, SEEK_CUR) == 0));
            if (!read_ok) {
                fprintf(stderr, "\x1b[1;31mError: Failed skipping record [%zu] uolo.\x1b[0m\n", i);
                *src_file_ok = false;
                break;
            }
            continue;
        }
        if (flags & CSV) {
            ls.birthdate = (date_t){0};
            ls.name          = read_string(srcfile);
            ls.phone_no      = read_string(srcfile);
            ls.qualification = read_string(srcfile);
            ls.job_role      = read_string(srcfile);
            long long dob_pos = ftell_64bit(srcfile);
            read_ok = (ls.name != NULL && ls.phone_no != NULL && ls.qualification != NULL && 
                    ls.job_role != NULL && fread(&ls.birthdate, sizeof(date_t), 1, srcfile) == 1 && 
                    (dob_pos > -1) && fread(&ls.gender, sizeof(unsigned char), 1, srcfile) == 1);

            if (read_ok) {
                if (k == 0) {
                    if (flags & MAX_WIDTH) {
                        fprintf(dstfile, "#,NAME,PHONE NO.,DATE OF BIRTH,AGE,GENDER,QUALIFICATION,JOB ROLE\n");
                    } else {
                        fprintf(dstfile, "#,NAME,PHONE,DOB,AGE,GENDER,QUAL,JOB\n");
                    }
                }
                fprintf(dstfile, "%d,", (int)i);

                print_csv_field(dstfile, ls.name);
                fputc(',', dstfile);

                print_csv_field(dstfile, ls.phone_no);
                fputc(',', dstfile);

                if (flags & MAX_WIDTH) {
                    char month[10];
                    strcpy(month, month_name_variations[1][ls.birthdate.month - 1]);
                    month[0] = toupper((int)month[0]);
                    fprintf(dstfile, "\"%s %hhu, %04hu\",%d,", month, ls.birthdate.day, ls.birthdate.year, get_age(ls.birthdate));
                } else {
                    fprintf(dstfile, "%02hhu-%02hhu-%04hu,%d,", ls.birthdate.day, ls.birthdate.month, ls.birthdate.year, get_age(ls.birthdate));
                }

                char gender_char[2] = {(char)ls.gender, '\0'};
                print_csv_field(dstfile, !(flags & MAX_WIDTH) ? gender_char : ((ls.gender == 'm') ? "Male" : "Female"));
                fputc(',', dstfile);

                print_csv_field(dstfile, ls.qualification);
                fputc(',', dstfile);

                print_csv_field(dstfile, ls.job_role);
                fputc('\n', dstfile);

                release_string(ls.name); ls.name = NULL;
                release_string(ls.phone_no); ls.phone_no = NULL;
                release_string(ls.qualification); ls.qualification = NULL;
                release_string(ls.job_role); ls.job_role = NULL;
                ls.birthdate = (date_t){0};
                ls.gender = '\0';
                k++;
                if (k == exp_count) {
                    fprintf(dstfile, ",,,,,,,");
                }
                continue;
            } else {
                release_string(ls.name); ls.name = NULL;
                release_string(ls.phone_no); ls.phone_no = NULL;
                release_string(ls.qualification); ls.qualification = NULL;
                release_string(ls.job_role); ls.job_role = NULL;
                fprintf(stderr, "\x1b[1;31mError: Failed reading record [%zu].\x1b[0m\n", i);
                *src_file_ok = false;
                break;
            }
        } 
        if (flags & TXT) {
            ls.birthdate = (date_t){0};
            ls.name          = read_string(srcfile);
            ls.phone_no      = read_string(srcfile);
            ls.qualification = read_string(srcfile);
            ls.job_role      = read_string(srcfile);
            long long dob_pos = ftell_64bit(srcfile);
            read_ok = (ls.name != NULL && ls.phone_no != NULL && ls.qualification != NULL && 
                    ls.job_role != NULL && fread(&ls.birthdate, sizeof(date_t), 1, srcfile) == 1 && 
                    (dob_pos > -1) && fread(&ls.gender, sizeof(unsigned char), 1, srcfile) == 1);

            if (read_ok) {
                char dob_str[19] = {0};
                snprintf(dob_str, sizeof(dob_str), "%s %hhu, %hu", month_name_variations[1][ls.birthdate.month - 1], ls.birthdate.day, ls.birthdate.year);
                int age = get_age(ls.birthdate);
                if (k == 0)
                {
                    fprintf(dstfile, "+-%.*s---%.*s---%.*s---%.*s---%.*s---%.*s---%.*s---%.*s-+\n",
                            index_len, sep_fill,
                            column_length[0], sep_fill,
                            column_length[1], sep_fill,
                            column_length[2], sep_fill,
                            column_length[3], sep_fill,
                            column_length[4], sep_fill,
                            column_length[5], sep_fill,
                            column_length[6], sep_fill);
                    fprintf(dstfile, "| %-*s | %-*s | %*s | %-*s | %-*s | %*s | %*s | %*s |\n", index_len, "#", 
                            column_length[0], "NAME", column_length[1], "PHONE NO.", column_length[2], "DATE OF BIRTH", column_length[3], "AGE", 
                            column_length[4], "GENDER", column_length[5], "QUALIFICATION", column_length[6], "JOB TITLE");
                    fprintf(dstfile, "+-%.*s---%.*s---%.*s---%.*s---%.*s---%.*s---%.*s---%.*s-+\n",
                            index_len, sep_fill,
                            column_length[0], sep_fill,
                            column_length[1], sep_fill,
                            column_length[2], sep_fill,
                            column_length[3], sep_fill,
                            column_length[4], sep_fill,
                            column_length[5], sep_fill,
                            column_length[6], sep_fill);
                }

                fprintf(dstfile, "| %-*d | %-*s | %*s | %*s | %*d | %-*s | %*s | %*s |\n", 
                        index_len, (int)i, 
                        column_length[0], ls.name, 
                        column_length[1], ls.phone_no, 
                        column_length[2], dob_str, 
                        column_length[3], age, 
                        column_length[4], ((ls.gender == 'm') ? "Male" : "Female"), 
                        column_length[5], ls.qualification, 
                        column_length[6], ls.job_role);

                release_string(ls.name); ls.name = NULL;
                release_string(ls.phone_no); ls.phone_no = NULL;
                release_string(ls.qualification); ls.qualification = NULL;
                release_string(ls.job_role); ls.job_role = NULL;
                ls.birthdate = (date_t){0};
                ls.gender = '\0';
                k++;

                if (k == exp_count) 
                {
                    fprintf(dstfile, "+-%.*s---%.*s---%.*s---%.*s---%.*s---%.*s---%.*s---%.*s-+\n",
                            index_len, sep_fill,
                            column_length[0], sep_fill,
                            column_length[1], sep_fill,
                            column_length[2], sep_fill,
                            column_length[3], sep_fill,
                            column_length[4], sep_fill,
                            column_length[5], sep_fill,
                            column_length[6], sep_fill);
                    fprintf(dstfile, "[ Exported %d results | %d - %d | from %lld entries | from file: \"%s\" ]\n", exp_count, export_indexes[0], export_indexes[exp_count - 1] + 1, (long long)curr_elements, src_filename);
                }
                continue;
            } else {
                release_string(ls.name); ls.name = NULL;
                release_string(ls.phone_no); ls.phone_no = NULL;
                release_string(ls.qualification); ls.qualification = NULL;
                release_string(ls.job_role); ls.job_role = NULL;
                fprintf(stderr, "\x1b[1;31mError: Failed reading record [%zu].\x1b[0m\n", i);
                *src_file_ok = false;
                break;
            }
        }
    }
    bool export_ok = (*src_file_ok && k == exp_count && !ferror(dstfile));
    if (fclose(dstfile) == EOF) {
        export_ok = false;
    }
    if (!export_ok) {
        remove(dst_filename);
    }
    return (export_ok && *src_file_ok);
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