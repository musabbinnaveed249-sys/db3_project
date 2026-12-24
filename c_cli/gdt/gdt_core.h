#pragma once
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
#include <errno.h>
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
void free_string_array(char **str_array, int elements) {
    for (int i = 0; i < elements; i++) {
        free(str_array[i]);
        str_array[i] = NULL;
    }
    free(str_array);
    str_array = NULL;
}
