#pragma once
#include <gdt/gdt_core.h>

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
