#pragma once
#include <errno.h>
#include <gdt/gdt_core.h>
#include <gdt/gdt_records.h>
#include <gdt/gdt_codec.h>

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
