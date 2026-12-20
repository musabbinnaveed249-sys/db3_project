// #pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <getdatatypes3.h>
#include <string.h>

#define CSV_IMPORT_BATCH 1024
#define MEMORY_LOAD_LIMIT 1000

/*
Keep getdatatypes3.h in the same folder as source code.

When compiling on Windows: (std:c17 or std:c11)
for debugging:
cl /Zi /Zc:preprocessor /std:c11 /utf-8 /Gy /GL /O2 /I. /W3 /wd4996 /fsanitize=address dataframetable3.c /Fe:db3.exe /link /OPT:REF /DEBUG
for production:
cl /Zc:preprocessor /std:c11 /utf-8 /Gy /GL /O2 /I. dataframetable3.c /Fe:db3.exe /link /OPT:REF

When compiling on Linux/MacOS: (std=gnu11 or std=gnu17 or std=gnu23)
for debugging:
gcc-16 -D_FILE_OFFSET_BITS=64 -std=gnu11 -Wall -Wextra -O2 -fsanitize=address -I. dataframetable3.c -o db3
for production:
gcc-16 -D_FILE_OFFSET_BITS=64 -std=gnu11 -O2 -I. dataframetable3.c -o db3
*/

/*pass csv_profiles as a NULL pointer, and profile_count to retrieve the data.*/
bool valid_csv_data(const char *filename, profile** csv_profiles, int *profile_count, size_t batch_size, long long *checkpoint) { 
    *profile_count = 0;
    FILE *csv = fopen(filename, "rb");
    if (csv == NULL) {
        perror("\x1b[1;31mCSV Error");
        fprintf(stderr, "\x1b[0m");
        return false;
    }
    int name_col = INT_MAX;
    int phone_col = INT_MAX; 
    int job_col = INT_MAX; 
    int qual_col = INT_MAX;
    int dob_col = INT_MAX;
    int gender_col = INT_MAX;
    int column_count = 0;
    bool last_row = false;
    char **heading_row = read_csv_row(csv, &column_count, &last_row);
    for (int i = 0; i < column_count; i++) {
        if (to_lower_strcmp(heading_row[i], "name")) {
            if (name_col != INT_MAX) {
                fprintf(stderr, "\x1b[1;31mRepeated header: '%s' cannot be the header of both column #%d and column #%d\x1b[0m\n", heading_row[i], i, name_col);
                free_string_array(heading_row, column_count);
                if (fclose(csv) == EOF) {
                    fprintf(stderr, "\x1b[1;31m");
                    perror("Unable to close file");
                    fprintf(stderr, "\x1b[0m");
                }
                return false;
            }
            name_col = i;
        } else if (to_lower_strcmp(heading_row[i], "phone") || to_lower_strcmp(heading_row[i], "phone no.")) {
            if (phone_col != INT_MAX) {
                fprintf(stderr, "\x1b[1;31mRepeated header: '%s' cannot be the header of both column #%d and column #%d\x1b[0m\n", heading_row[i], i, phone_col);
                free_string_array(heading_row, column_count);
                if (fclose(csv) == EOF) {
                    fprintf(stderr, "\x1b[1;31m");
                    perror("Unable to close file");
                    fprintf(stderr, "\x1b[0m");
                }
                return false;
            }
            phone_col = i;
        } else if (to_lower_strcmp(heading_row[i], "dob") || to_lower_strcmp(heading_row[i], "date of birth")) {
            if (dob_col != INT_MAX) {
                fprintf(stderr, "\x1b[1;31mRepeated header: '%s' cannot be the header of both column #%d and column #%d\x1b[0m\n", heading_row[i], i, dob_col);
                free_string_array(heading_row, column_count);
                if (fclose(csv) == EOF) {
                    fprintf(stderr, "\x1b[1;31m");
                    perror("Unable to close file");
                    fprintf(stderr, "\x1b[0m");
                }
                return false;
            }
            dob_col = i;
        } else if (to_lower_strcmp(heading_row[i], "gender")) {
            if (gender_col != INT_MAX) {
                fprintf(stderr, "\x1b[1;31mRepeated header: '%s' cannot be the header of both column #%d and column #%d\x1b[0m\n", heading_row[i], i, gender_col);
                free_string_array(heading_row, column_count);
                if (fclose(csv) == EOF) {
                    fprintf(stderr, "\x1b[1;31m");
                    perror("Unable to close file");
                    fprintf(stderr, "\x1b[0m");
                }
                return false;
            }
            gender_col = i;
        } else if (to_lower_strcmp(heading_row[i], "qual") || to_lower_strcmp(heading_row[i], "qualification")) {
            if (qual_col != INT_MAX) {
                fprintf(stderr, "\x1b[1;31mRepeated header: '%s' cannot be the header of both column #%d and column #%d\x1b[0m\n", heading_row[i], i, qual_col);
                free_string_array(heading_row, column_count);
                if (fclose(csv) == EOF) {
                    fprintf(stderr, "\x1b[1;31m");
                    perror("Unable to close file");
                    fprintf(stderr, "\x1b[0m");
                }
                return false;
            }
            qual_col = i;
        } else if (to_lower_strcmp(heading_row[i], "job") || to_lower_strcmp(heading_row[i], "job role")) {
            if (job_col != INT_MAX) {
                fprintf(stderr, "\x1b[1;31mRepeated header: '%s' cannot be the header of both column #%d and column #%d\x1b[0m\n", heading_row[i], i, job_col);
                free_string_array(heading_row, column_count);
                if (fclose(csv) == EOF) {
                    fprintf(stderr, "\x1b[1;31m");
                    perror("Unable to close file");
                    fprintf(stderr, "\x1b[0m");
                }
                return false;
            }
            job_col = i;
        }
    }
    if (name_col == INT_MAX || job_col == INT_MAX || dob_col == INT_MAX || gender_col == INT_MAX || qual_col == INT_MAX || phone_col == INT_MAX) {
        fprintf(stderr, "\x1b[1;31m Missing header(s) for flags: (");
        if (name_col == INT_MAX)     fprintf(stderr, " -name");
        if (phone_col == INT_MAX)     fprintf(stderr, " -phone");
        if (dob_col == INT_MAX)     fprintf(stderr, " -dob");
        if (gender_col == INT_MAX)     fprintf(stderr, " -gender");
        if (qual_col == INT_MAX)     fprintf(stderr, " -qual");
        if (job_col == INT_MAX)     fprintf(stderr, " -job");
        fprintf(stderr, ").\x1b[0m\n");
        if (fclose(csv) == EOF) {
            fprintf(stderr, "\x1b[1;31m");
            perror("Unable to close file");
            fprintf(stderr, "\x1b[0m");
        }
        free_string_array(heading_row, column_count); 
        return false;
    }
    if (last_row) {
        fprintf(stderr, "\x1b[1;31mThe CSV file is empty, data cannot be appended.\x1b[0m\n");
        if (fclose(csv) == EOF) {
            fprintf(stderr, "\x1b[1;31m");
            perror("Unable to close file");
            fprintf(stderr, "\x1b[0m");
        }
        free_string_array(heading_row, column_count);
        return false;
    }
    int data_col = 0;
    free_string_array(heading_row, column_count);
    if (*checkpoint == 0) {
        *checkpoint = ftell_64bit(csv);
    } else if (fseek_64bit(csv, *checkpoint, SEEK_SET) != 0) {
        *checkpoint = -1;
    }
    if (*checkpoint < 0) {
        fprintf(stderr, "\x1b[1;31mUnknown Error while reading CSV file: '%s'.\x1b[0m\n", filename);
        if (fclose(csv) == EOF) {
            fprintf(stderr, "\x1b[1;31m");
            perror("Unable to close file");
            fprintf(stderr, "\x1b[0m");
        }
        return false;
    }
    size_t entry_count = 0;
    size_t req_mem = 8;
    *csv_profiles = calloc(req_mem, sizeof(profile));
    bool registered = false;
    uint32_t *hash_arr = calloc(req_mem, sizeof(uint32_t));
    if (*csv_profiles == NULL || hash_arr == NULL || !(registered = register_string((char *)*csv_profiles))) {
        if (!registered) {
            free(*csv_profiles);
            free(hash_arr);
            *csv_profiles = NULL;
        }
        fprintf(stderr, "\x1b[1;31mError: Memory allocation failed.\x1b[0m\n");
        if (fclose(csv) == EOF) {
            fprintf(stderr, "\x1b[1;31m");
            perror("Unable to close file");
            fprintf(stderr, "\x1b[0m");
        }
        return false;
    }
    while (!last_row && entry_count < batch_size) {
        if (entry_count + 2 > req_mem) {
            if (req_mem > SIZE_MAX / 2) {
                release_profile_data(csv_profiles, (int)entry_count);
                free(hash_arr);
                fprintf(stderr, "\x1b[1;31mInsufficient RAM space.\x1b[0m\n");
                if (fclose(csv) == EOF) {
                    fprintf(stderr, "\x1b[1;31m");
                    perror("Unable to close file");
                    fprintf(stderr, "\x1b[0m");
                }
                exit(1);
            }
            req_mem *= 2;
            uint32_t *tmp_hash = realloc(hash_arr, req_mem * sizeof(uint32_t));
            profile *tmp = calloc(req_mem, sizeof(profile));
            if (tmp_hash == NULL || tmp == NULL || !register_string((char *)tmp)) {
                free(tmp);
                if (!tmp_hash) {free(hash_arr);}
                else           {free(tmp_hash);}
                release_profile_data(csv_profiles, (int)entry_count);
                *csv_profiles = NULL;
                fprintf(stderr, "\x1b[1;31mError: Memory allocation failed.\x1b[0m\n");
                if (fclose(csv) == EOF) {
                    fprintf(stderr, "\x1b[1;31m");
                    perror("Unable to close file");
                    fprintf(stderr, "\x1b[0m");
                }
                return false;
            }
            memcpy(tmp, *csv_profiles, entry_count * sizeof(profile));
            release_string((char *)*csv_profiles);
            *csv_profiles = tmp;
            hash_arr = tmp_hash;
        }
        char **data_row = read_csv_row(csv, &data_col, &last_row);
        if (data_row == NULL && last_row) {
            break;
        }
        if (data_col < column_count) {
            fprintf(stderr, "\x1b[1;31mCSV File: Missing columns, possible file corruption.\x1b[0m\n");
            free_string_array(data_row, data_col);
            release_profile_data(csv_profiles, (int)entry_count);
            free(hash_arr);
            if (fclose(csv) == EOF) {
                fprintf(stderr, "\x1b[1;31m");
                perror("Unable to close file");
                fprintf(stderr, "\x1b[0m");
            }
            *csv_profiles = NULL;
            return false;
        }
        date_t parsed_dob = {0};
        int parsed_age = -1;
        unsigned char parsed_gender;
        size_t name_len = strlen(data_row[name_col]);
        size_t phone_len = strlen(data_row[phone_col]);
        size_t qual_len = strlen(data_row[qual_col]);
        size_t job_len = strlen(data_row[job_col]);
        bool name_invalid =   (data_row[name_col] != NULL && name_len > MAX_PROFILE_FIELD_LENGTH);
        bool phone_invalid =  (data_row[phone_col] != NULL && phone_len > MAX_PROFILE_FIELD_LENGTH);
        bool qual_invalid =   (data_row[qual_col] != NULL && qual_len > MAX_PROFILE_FIELD_LENGTH);
        bool job_invalid =    (data_row[job_col] != NULL && job_len > MAX_PROFILE_FIELD_LENGTH);
        bool dob_invalid =    (!get_any_date(data_row[dob_col], &parsed_dob, modiftag) || (parsed_age = get_age(parsed_dob)) < 16 || parsed_age > 150);
        bool gender_invalid = ((parsed_gender = parse_gender(data_row[gender_col])) == 0);
        if (last_row) {
            bool all_empty = true;
            for (int k = 0; k < data_col; k++) {
                if (strcmp(data_row[k], "") != 0) {
                    all_empty = false;
                    break;
                }
            }
            if (all_empty) {
                free_string_array(data_row, data_col);
                continue;
            }
        }
        if (name_invalid || phone_invalid || qual_invalid || job_invalid || dob_invalid || gender_invalid) {
            fprintf(stderr, "\x1b[1;31mEntry #%zu has the following invalid fields: \x1b[1;33m\n", entry_count);
            if (name_invalid)   {fprintf(stderr, "-name \"%s\"\n", data_row[name_col]);}
            if (phone_invalid)  {fprintf(stderr, "-phone \"%s\"\n", data_row[phone_col]);}
            if (qual_invalid)   {fprintf(stderr, "-qual \"%s\"\n", data_row[qual_col]);}
            if (job_invalid)    {fprintf(stderr, "-job \"%s\"\n", data_row[job_col]);}
            if (dob_invalid)    {fprintf(stderr, "-dob \"%s\"\n", data_row[dob_col]);}
            if (gender_invalid) {fprintf(stderr, "-gender \"%s\"\n", data_row[gender_col]);}
            fprintf(stderr, "\x1b[0m");
            free_string_array(data_row, data_col);
            release_profile_data(csv_profiles, (int)entry_count);
            free(hash_arr);
            if (fclose(csv) == EOF) {
                fprintf(stderr, "\x1b[1;31m");
                perror("Unable to close file");
                fprintf(stderr, "\x1b[0m");
            }
            *csv_profiles = NULL;
            return false;
        }
        for (int i = 0; i < data_col; i++) {
            if (i != name_col && i != phone_col && i != job_col && i != qual_col) {
                free(data_row[i]);
                data_row[i] = NULL;
            }
        }
        hash_arr[entry_count] = 0;
        for (size_t i = 0; i < name_len; i++) {
            hash_arr[entry_count] += (uint32_t)tolower((unsigned char)data_row[name_col][i]);
            hash_arr[entry_count] *= 17;
        }
        for (size_t i = 0; i < phone_len; i++) {
            hash_arr[entry_count] += (uint32_t)tolower((unsigned char)data_row[phone_col][i]);
            hash_arr[entry_count] *= 17;
        }
        for (size_t i = 0; i < qual_len; i++) {
            hash_arr[entry_count] += (uint32_t)tolower((unsigned char)data_row[qual_col][i]);
            hash_arr[entry_count] *= 17;
        }
        for (size_t i = 0; i < job_len; i++) {
            hash_arr[entry_count] += (uint32_t)tolower((unsigned char)data_row[job_col][i]);
            hash_arr[entry_count] *= 17;
        }

        (*csv_profiles)[entry_count].name = data_row[name_col];
        (*csv_profiles)[entry_count].phone_no = data_row[phone_col];
        (*csv_profiles)[entry_count].qualification = data_row[qual_col];
        (*csv_profiles)[entry_count].job_role = data_row[job_col];

        data_row[name_col] = NULL;
        data_row[phone_col] = NULL;
        data_row[qual_col] = NULL;
        data_row[job_col] = NULL;

        if (!register_string((*csv_profiles)[entry_count].name) ||
            !register_string((*csv_profiles)[entry_count].phone_no) ||
            !register_string((*csv_profiles)[entry_count].qualification) ||
            !register_string((*csv_profiles)[entry_count].job_role)) {

            free_string_array(data_row, data_col);
            release_profile_data(csv_profiles, (int)entry_count + 1);
            free(hash_arr);
            fprintf(stderr, "\x1b[1;31mError: Memory allocation failed.\x1b[0m\n");
            if (fclose(csv) == EOF) {
                fprintf(stderr, "\x1b[1;31m");
                perror("Unable to close file");
                fprintf(stderr, "\x1b[0m");
            }

            *csv_profiles = NULL;
            return false;
        }
        (*csv_profiles)[entry_count].birthdate = parsed_dob;
        (*csv_profiles)[entry_count].gender = parsed_gender;
        hash_arr[entry_count] += ((uint32_t)(parsed_dob.day) << 24) + ((uint32_t)(parsed_dob.month) << 16) + (uint32_t)parsed_dob.year;
        hash_arr[entry_count] *= 17;
        hash_arr[entry_count] += (parsed_gender == 'm')? 1 : 0;
        free(data_row);
        data_row = NULL;
        for (size_t i = 0; i < entry_count; i++) {
            if (hash_arr[entry_count] != hash_arr[i] || 
                (*csv_profiles)[entry_count].birthdate.day != (*csv_profiles)[i].birthdate.day || 
                (*csv_profiles)[entry_count].birthdate.month != (*csv_profiles)[i].birthdate.month || 
                (*csv_profiles)[entry_count].birthdate.year != (*csv_profiles)[i].birthdate.year || 
                (*csv_profiles)[entry_count].gender != (*csv_profiles)[i].gender) 
            {
                continue;
            }
            bool repeated_profile = (to_lower_strcmp((*csv_profiles)[entry_count].name, (*csv_profiles)[i].name) &&
                                     to_lower_strcmp((*csv_profiles)[entry_count].phone_no, (*csv_profiles)[i].phone_no) && 
                                     to_lower_strcmp((*csv_profiles)[entry_count].qualification, (*csv_profiles)[i].qualification) &&
                                     to_lower_strcmp((*csv_profiles)[entry_count].job_role, (*csv_profiles)[i].job_role));
            if (repeated_profile) {
                fprintf(stderr, "\x1b[1;31mRepeated Entry: Entry #%zu is identical to Entry #%zu.\x1b[0m\n", i, entry_count);
                release_profile_data(csv_profiles, (int)entry_count + 1);
                free(hash_arr);
                if (fclose(csv) == EOF) {
                    fprintf(stderr, "\x1b[1;31m");
                    perror("Unable to close file");
                    fprintf(stderr, "\x1b[0m");
                }
                *csv_profiles = NULL;
                return false;
            }
        }
        entry_count++;
    }
    if ((*checkpoint = ftell_64bit(csv)) < 0) {
        fprintf(stderr, "\x1b[1;31mUnknown Error while reading CSV file: '%s'.\x1b[0m\n", filename);
        release_profile_data(csv_profiles, (int)entry_count);
        free(hash_arr);
        fclose(csv);
        *csv_profiles = NULL;
        return false;
    }
    if (entry_count + 1 != req_mem) {
        profile *tmp = calloc(entry_count + 1, sizeof(profile));
        if (tmp == NULL || !register_string((char *)tmp)) {
            free(tmp);
            release_profile_data(csv_profiles, (int)entry_count);
            free(hash_arr);
            *csv_profiles = NULL;
            fprintf(stderr, "\x1b[1;31mError: Memory allocation failed.\x1b[0m\n");
            if (fclose(csv) == EOF) {
                fprintf(stderr, "\x1b[1;31m");
                perror("Unable to close file");
                fprintf(stderr, "\x1b[0m");
            }
            return false;
        }
        memcpy(tmp, *csv_profiles, entry_count * sizeof(profile));
        release_string((char *)*csv_profiles);
        *csv_profiles = tmp;
    }
    if (fclose(csv) == EOF) {
        fprintf(stderr, "\x1b[1;31m");
        perror("Unable to close file");
        fprintf(stderr, "\x1b[0m");
        release_profile_data(csv_profiles, (int)entry_count);
        free(hash_arr);
        *csv_profiles = NULL;
        exit(1);
    }
    *profile_count = (int)entry_count;  
    free(hash_arr);
    return true;
} 

/*
Suppose you set: 
```
char *user_input = "Hello World \"Program Usage\"";
int arg_count = 0;
char **cmd = parse_command(user_input, &arg_count);
```
Then to free the allocated array use:
```
free_string_array(cmd, arg_count);
```
Keep in mind arg_count may return negative numbers on error so check that before freeing*/
char **parse_command(const char* str, int *arglen) {
    size_t mem_lim = 8;
    char **parsed_set = malloc(mem_lim * sizeof(*parsed_set));
    if (parsed_set == NULL) {
        fprintf(stderr, "\x1b[1;31m. Command Parsing Failure");
        *arglen = -1;
        return NULL;
    }
    char c;
    size_t k = 0, i = 0, j = 0;
    /*k - string count, i - read characters from source string, j - characters of dest string[k]*/
    bool start_qoute = false;
    while (str[i] != '\0') {
        bool next_keyword = false;
        j = 0;
        if (k >= mem_lim) {
            mem_lim *= 2;
            char **tmp = realloc(parsed_set, mem_lim * sizeof(*parsed_set));
            if (tmp == NULL) {
                free_string_array(parsed_set, (int)k);
                fprintf(stderr, "\x1b[1;31mError: Memory allocation for parsed command failed or Memory allocation overflow.\x1b[0m\n");
                *arglen = -2;
                return NULL;
            }
            parsed_set = tmp;
        }
        while (str[i] != '\0' && !start_qoute && str[i] == ' ') {
            i++;
        }
        if (str[i] == '\0') {break;} // is this line redundant?
        parsed_set[k] = malloc((j+1)*sizeof(char));
        if (parsed_set[k] == NULL) {
            free_string_array(parsed_set, (int)k+1);
            fprintf(stderr, "\x1b[1;31mError: Memory allocation for parsed command failed or Memory allocation overflow.\x1b[0m\n");
            *arglen = -3;
            return NULL;
        }
        while (str[i] != '\0' && !next_keyword) {
            c = str[i++];
            char *tmp;
            if (j > SIZE_MAX - 2 || (tmp = realloc(parsed_set[k], (j+2)*sizeof(char))) == NULL) {
                free_string_array(parsed_set, (int)k+1);
                fprintf(stderr, "\x1b[1;31mError: Memory allocation for parsed command failed or Memory allocation overflow.\x1b[0m\n");
                *arglen = -3;
                return NULL;
            }
            parsed_set[k] = tmp;
            if (c == '"') {
                if (start_qoute) {
                    start_qoute = false, next_keyword = true;
                    break;
                } else {
                    start_qoute = true;
                    continue;
                }
            } else if (c == ' ' && !start_qoute) {
                next_keyword = true;
                break;
            }
            parsed_set[k][j++] = c;
        }
        parsed_set[k++][j] = '\0';
        if (k == 255) {
            break;
        }
    }
    *arglen = (parsed_set != NULL) ? (int)k : -1;
    return parsed_set;
}



int execute_command(profile *fld, char **cmd_parsed, int arg_count, int *age_fld) {
    char *cmd_av_f1[] = {"-name", "-phone", "-qual", "-job", "-dob", "-gender", "-age"};
    char **fields[] = {&fld->name, &fld->phone_no, &fld->qualification, &fld->job_role};
    int seen_index[] = {INT_MAX, INT_MAX, INT_MAX, INT_MAX, INT_MAX, INT_MAX, INT_MAX};
    bool any_matched = false;
    for (int k = 1; k + 1 < arg_count; k += 2) {
        int p = 0;
        while (p < 7 && strcmp(cmd_parsed[k], cmd_av_f1[p]) != 0) {p++;}
        if (p == 7 || (p == 6 && age_fld == NULL)) {continue;}

        any_matched = true;

        for (int m = 0; m < 7; m++) {
            if (seen_index[m] == INT_MAX) { 
                seen_index[m] = p; 
                break; 
            } else if (seen_index[m] == p) {
                fprintf(stderr, "\x1b[1;31mError: Argument repetition: %s.\x1b[0m\n", cmd_parsed[k]);    
                return 1;
            }
        }
        char *new_value = malloc(strlen(cmd_parsed[k+1]) + 1);
        if (new_value == NULL || !register_string(new_value)) {
            fprintf(stderr, "\x1b[1;31mError: Memory allocation failed or Memory allocation overflow.\x1b[0m\n");
            free(new_value);
            return 404;
        }
        if (p < 4 && (cmd_parsed[k+1][0] == '\0' || strcmp("All", cmd_parsed[k+1]) == 0)) {
            release_string(new_value);
            new_value = NULL;
        } else {
            strcpy(new_value, cmd_parsed[k+1]);
        }
        if (p == 4) {
            date_t parsed_dob = {0};
            if (new_value[0] == '\0' || strcmp(new_value, "All") == 0) {
                fld->birthdate = (date_t){0};
            } else if (!get_any_date(new_value, &parsed_dob, ((!age_fld) ? modiftag : filtertag)) || (!age_fld && get_age(parsed_dob) > 150)) {
                fprintf(stderr, "\x1b[1;31mInvalid argument: '-dob %s'. ", new_value);
                release_string(new_value);
                return 4;
            } else {
                fld->birthdate = parsed_dob;
            }
            release_string(new_value);
            continue;
        }
        if (p == 5) {
            if (new_value[0] == '\0' || strcmp(new_value, "All") == 0) {
                fld->gender = 0;
                release_string(new_value);
                continue;
            }
            unsigned char parsed_gender = parse_gender(new_value);
            if (parsed_gender == 0) {
                fprintf(stderr, "\x1b[1;31mInvalid argument: '-gender %s'. Valid values: {male, female, m, f}.\x1b[0m\n", new_value);
                release_string(new_value);
                return 1;
            }
            fld->gender = parsed_gender;
            release_string(new_value);
            continue;
        }
        if (p == 6) {
            int len = (int)strlen(new_value);
            bool invalid_age = (len < 1 || len > 3);
            for (int i = 0; !invalid_age && new_value[i] != '\0'; i++) {
                if (((len == 3 && i > 0) || len == 2 || len == 1) && (new_value[i] < '0' || new_value[i] > '9')) {
                    invalid_age = true;
                } else if ((len == 3 && i == 0) && (new_value[i] < '0' || new_value[i] > '1')) {
                    invalid_age = true;
                }
            }
            long parsed_age = strtol(new_value, NULL, 10);
            if (parsed_age > 150) {
                invalid_age = true;
            }
            if (invalid_age) {
                fprintf(stderr, "\x1b[1;31mInvalid argument: '-age %s'. ", new_value);
                release_string(new_value);
                return 3;
            }
            *age_fld = (int)parsed_age;
            release_string(new_value);
            continue;
        }
        if (p < 4)      {release_string(*fields[p]); *fields[p] = new_value;}
    }
    if (!any_matched) {
        fprintf(stderr, "\x1b[1;33m No valid arguments found. Use can use: {\"-name [arg]\", \"-phone [arg]\", \"-qual [arg]\", \"-job [arg]\", \"-dob [arg]\", \"-gender [arg]\"%s} \x1b[0m\n", (!age_fld) ? "" : ", \"-age [arg]\"");
        return 2;
    }
    return 0;
}


bool add_mbin_ext(char **filename_address) {
    size_t len_fn;
    if ((len_fn = strlen(*filename_address)) < 6 || strcmp(*filename_address+len_fn-6,".mbin3") != 0) {
        char *extended = malloc(len_fn + 7);
        if (extended == NULL) {
            fprintf(stderr, "\x1b[1;31mMemory allocation failed.\x1b[0m\n");
            return false;
        }
        strcpy(extended, *filename_address);
        strcat(extended, ".mbin3");
        release_string(*filename_address);
        *filename_address = NULL;
        if (!register_string(extended)) {
            free(extended);
            return false;
        }
        *filename_address = extended;
        return true;
    }
    return true;
}

#define FILE_PROMPT 0b1
#define PASSWORD_PROMPT 0b10

int main(int argc, char *argv[]) {
    char *password = NULL;
    char *filename = NULL;
    int default_lim = 100;
    uint8_t prompt = (FILE_PROMPT | PASSWORD_PROMPT);
    int ag = 1;
    if (ag < argc && strcmp(argv[ag], "-lim") != 0 && strcmp(argv[ag], "-pswrd") != 0 && strcmp(argv[ag], "-password") != 0) {
        filename = malloc(strlen(argv[ag]) + 1);
        if (filename == NULL) {
            fprintf(stderr, "\x1b[1;31mUnknown Error! Failed to open/create file: '%s'.\x1b[0m\n", argv[ag]);
            return 1;
        }
        strcpy(filename, argv[ag]);
        prompt &= ~FILE_PROMPT;
        ag++;
    }
    for (; ag < argc; ag++) {
        if (strcmp(argv[ag], "-lim") == 0) {
            if (ag + 1 >= argc || !is_p_int(argv[ag + 1], 10)) {
                break;
            }
            default_lim = (int)strtoll(argv[ag + 1], NULL, 10);
            ag++;                       /* skip the value */
        } else if (strcmp(argv[ag], "-pswrd") == 0 || strcmp(argv[ag], "-password") == 0) {
            if (ag + 1 >= argc) {
                break;
            }
            if (!is_valid_password(argv[ag + 1])) {
                free(filename);
                return 1;
            }
            password = malloc(strlen(argv[ag + 1]) + 1);
            if (password == NULL || !register_string(password)) {
                fprintf(stderr, "\x1b[1;31mUnknown Error! Failed to parse the given password.\x1b[0m\n");
                free(password);
                free(filename);
                return 1;
            }
            strcpy(password, argv[ag + 1]);
            ag++;                       /* skip the value */
            prompt &= ~PASSWORD_PROMPT;
        } else {
            break;
        }
    }
    if (ag < argc) {
        fprintf(stderr, "\x1b[1;31mInvalid command-line argument: \"");
        for (int i = 1; i < argc - 1; i++) {
            fprintf(stderr, "%s ", argv[i]);
        }
        free(filename);
        fprintf(stderr, "%s\".\n\x1b[1;33mTry Instead: { \"<.mbin3 filename>\" \"-lim <int>\" or \"-pswrd <password>\" }\n             -lim in range (0, %d) (default 100);\x1b[0m\n", argv[argc - 1], MEMORY_LOAD_LIMIT);
        return 1;
    }
    if (default_lim < 0 || default_lim > MEMORY_LOAD_LIMIT) {
        if (default_lim < 0) { 
            fprintf(stderr, "\x1b[1;31mThe specified limit '%d' for \"displayed records\" cannot be negative.\x1b[0m\n", default_lim);
        } else { 
            fprintf(stderr, "\x1b[1;31mThe specified limit '%d' for \"displayed records\" must not exceed %d.\x1b[0m\n", default_lim, MEMORY_LOAD_LIMIT);
        }
        free(filename);
        return 1;
    }
    if (prompt & FILE_PROMPT) {
       while ((filename = get_string("Open/Create .mbin3 file: ")) == NULL) {}
    } else {
        if (!register_string(filename)) {
            fprintf(stderr, "\x1b[1;31mUnknown Error! Failed to open/create file: '%s'.\x1b[0m\n", filename);
            free(filename);
            return 1;
        }
    }
    if (!add_mbin_ext(&filename)) {
        fprintf(stderr, "\x1b[1;31mUnknown Error! Failed to open/create the file.\x1b[0m\n");
        return 1;
    }
    uint64_t password_hash[4] = {0};
    if (prompt & PASSWORD_PROMPT) {
        char *protected_answer = NULL;
        while ((protected_answer = get_string("\x1b[1;93mIs the database password-protected? \x1b[2m(default: \"No\")\x1b[0m [\x1b[1;92mY\x1b[1;93m/\x1b[1;91mN\x1b[1;93m]:\x1b[0m ")) == NULL ||
            (strcmp(protected_answer, "") != 0 && !to_lower_strcmp(protected_answer, "y") && !to_lower_strcmp(protected_answer, "yes") && !to_lower_strcmp(protected_answer, "n") && !to_lower_strcmp(protected_answer, "no"))) {
            release_string(protected_answer);
            protected_answer = NULL;
        }
        bool protected_db = !(protected_answer[0] == '\0' || protected_answer[0] == 'N' || protected_answer[0] == 'n');
        release_string(protected_answer);
        protected_answer = NULL;
        if (protected_db) {
            bool valid_password = true;
            while ((password = get_password(&valid_password, "\x1b[1;34mEnter password for \"%s\": \x1b[0m", filename)) == NULL && valid_password) {}
            if (password == NULL) {
                fprintf(stderr, "\x1b[1;31mA valid password is required to open this database.\x1b[0m\n");
                return 1;
            }
        }
    }
    if (!load_database(filename, password, password_hash)) {
        return 1;
    }    
    long long count = get_profile_count(filename);
    if (count < 0) {
        fprintf(stderr, "\x1b[1;31mUnsupported record count or record parsing failure.\x1b[0m\n");
        return 1;
    } else if (count > MAX_PROFILE_RECORDS) {
        fprintf(stderr, "\x1b[1;33mUnsupported record count. Count exceeds maximum record count (%lld).\x1b[0m\n", MAX_PROFILE_RECORDS);
        return 1;
    }
    int lower_limit = 0;
    int upper_limit = default_lim;
    if (upper_limit > (int)count) {
        upper_limit = (int)count;
    } 
    profile *employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);
    profile filter = {NULL, NULL, NULL, NULL, {0}, 0};
    int filter_age = 0;
    profile append = {NULL, NULL, NULL, NULL, {0}, 0}; 
    bool change_screen = true;
    enum {
        MODE_ESC = 1u << 0,   /* "x"    / "exit"      */
        MODE_F   = 1u << 1,   /* "f"    / "filter"    */
        MODE_U   = 1u << 2,   /* "u"    / "update"    */
        MODE_O   = 1u << 3,   /* "o"    / "overwrite" */
        MODE_A   = 1u << 4,   /* "a"    / "append"    */
        MODE_D   = 1u << 5,   /* "del"  / "delete"    */
        MODE_E   = 1u << 6,   /* "expt" / "export"    */
        MODE_S   = 1u << 7,   /* "s"    / "save"      */
    };
    unsigned char mode = 0;
    int results = 0;
    while (true) {
        int dynamic_overwrite = -1;
        count = get_profile_count(filename);
        if (count == -1) {
            filter.birthdate = (date_t){0};
            filter_age = 0;
            filter.gender = 0;
            release_string(filter.name);            filter.name = NULL;
            release_string(filter.phone_no);        filter.phone_no = NULL;
            release_string(filter.qualification);   filter.qualification = NULL;
            release_string(filter.job_role);        filter.job_role = NULL;
            release_previous_hash();
            while ((count = get_profile_count(filename)) < 0) {
                char *old_filename = filename;
                while ((filename = get_string("\x1b[1;31mFile not found. \x1b[1;33mOpen/Create another mbin3 file. \x1b[2m(give filename / abs_path)\x1b[1;33m: \x1b[0m")) == NULL) {}
                release_string(old_filename);
                if (!add_mbin_ext(&filename)) {
                    return 1;
                }
                if (!load_database(filename, password, password_hash)) {
                    return 1;
                }
                count = get_profile_count(filename);
                if (count < 0) {
                    fprintf(stderr, "\x1b[1;31mFailed to read: '%s' due to file corruption.\x1b[0m\n", filename);
                    return 1;
                }
            }
            if (count > MAX_PROFILE_RECORDS) {
                fprintf(stderr, "\x1b[1;33mUnsupported record count. Count exceeds maximum record count (%lld).\x1b[0m\n", MAX_PROFILE_RECORDS);
                break;
            }
            release_profile_data(&employee, upper_limit - lower_limit);
            upper_limit = default_lim;
            if (upper_limit > (int)count) {
                upper_limit = (int)count;
            }
            lower_limit = 0; 
            employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);
            change_screen = true;
        } else if (count < 0) {
            fprintf(stderr, "\x1b[1;31mUnsupported record count or record parsing failure.\x1b[0m\n");
            break;
        } else if (count > MAX_PROFILE_RECORDS) {
            fprintf(stderr, "\x1b[1;33mUnsupported record count. Count exceeds maximum record count (%lld).\x1b[0m\n", MAX_PROFILE_RECORDS);
            break;
        }
        int column_length[] = {4,9,13,3,6,13,9};
        for (int i = 0; i < upper_limit - lower_limit; i++) {
            char dob_str[19] = {0};
            if (strlen(employee[i].name) >= (size_t)column_length[0]) {
                column_length[0] = (int)strlen(employee[i].name);
            }
            if (strlen(employee[i].phone_no) >= (size_t)column_length[1]) {
                column_length[1] = (int)strlen(employee[i].phone_no);
            }
            snprintf(dob_str, sizeof(dob_str), "%s %hhu, %hu", month_name_variations[1][employee[i].birthdate.month - 1], employee[i].birthdate.day, employee[i].birthdate.year);
            if (strlen(dob_str) >= (size_t)column_length[2]) {
                column_length[2] = (int)strlen(dob_str);
            }
            if (strlen(employee[i].qualification) >= (size_t)column_length[5]) {
                column_length[5] = (int)strlen(employee[i].qualification);
            }
            if (strlen(employee[i].job_role) >= (size_t)column_length[6]) {
                column_length[6] = (int)strlen(employee[i].job_role);
            }
        }
        if (change_screen == true) {
            int index_len = (upper_limit > 0)? digit_len(upper_limit - 1, 10) : 1;
            results = 0;
            char filter_dob_day[3] = "DD";
            char filter_dob_month[3] = "MM";
            char filter_dob_year[5] = "YYYY";
            if (filter.birthdate.day != 0) {
                snprintf(filter_dob_day, sizeof(filter_dob_day), "%02hhu", (filter.birthdate.day % 100));
            }
            if (filter.birthdate.month != 0) {
                snprintf(filter_dob_month, sizeof(filter_dob_month), "%02hhu", (filter.birthdate.month % 100));
            } 
            if (filter.birthdate.year != 0) {
                snprintf(filter_dob_year, sizeof(filter_dob_year), "%04hu", (filter.birthdate.year % 10000));
            }
            printf("filter tags: (%s, %s, [%s/%s/%s], %d, %s, %s, %s) \n", 
                    filter.name == NULL? "All" : filter.name, 
                    filter.phone_no == NULL? "All" : filter.phone_no, 
                    filter_dob_day, filter_dob_month, filter_dob_year, filter_age, 
                    filter.gender == 0? "All" : ((filter.gender == 'm') ? "Male" : "Female"), 
                    filter.qualification == NULL? "All" : filter.qualification, 
                    filter.job_role == NULL? "All" : filter.job_role);

            
            printf("\x1b[7m\x1b[4m| %-*s | %-*s | %-*s | %*s | %-*s | %*s | %*s | %*s |\x1b[0m\n", index_len, "#", column_length[0], "NAME", column_length[1], "PHONE NO.",
                   column_length[2], "DATE OF BIRTH", column_length[3], "AGE", column_length[4], "GENDER", column_length[5], "QUALIFICATION", column_length[6], "JOB TITLE");

            for (int i = lower_limit; i < upper_limit; i++) {
                char employee_dob_str[19] = {0};
                snprintf(employee_dob_str, sizeof(employee_dob_str), "%s %hhu, %hu", month_name_variations[1][employee[i - lower_limit].birthdate.month - 1], employee[i - lower_limit].birthdate.day, employee[i - lower_limit].birthdate.year);                
                employee_dob_str[0] = toupper((int)employee_dob_str[0]);
                int employee_age = get_age(employee[i - lower_limit].birthdate);
                if ((filter.name == NULL          || to_lower_strncmp(filter.name, employee[i - lower_limit].name, strlen(filter.name))) && 
                    (filter.phone_no == NULL      || to_lower_strncmp(filter.phone_no, employee[i - lower_limit].phone_no, strlen(filter.phone_no)) ) && 
                    (filter_age == 0              || filter_age == employee_age) &&
                    (filter.birthdate.day == 0    || filter.birthdate.day == employee[i - lower_limit].birthdate.day) && 
                    (filter.birthdate.month == 0  || filter.birthdate.month == employee[i - lower_limit].birthdate.month) &&
                    (filter.birthdate.year == 0   || filter.birthdate.year == employee[i - lower_limit].birthdate.year) &&  
                    (filter.gender == 0           || filter.gender == employee[i - lower_limit].gender) && 
                    (filter.qualification == NULL || to_lower_strncmp(filter.qualification, employee[i - lower_limit].qualification, strlen(filter.qualification))) && 
                    (filter.job_role == NULL      || to_lower_strncmp(filter.job_role, employee[i - lower_limit].job_role, strlen(filter.job_role)))) 
                    {
                    printf("| %-*d | %-*s | %*s | %*s | %*d | %-*s | %*s | %*s |\n", 
                            index_len, i,
                            column_length[0], employee[i - lower_limit].name, 
                            column_length[1], employee[i - lower_limit].phone_no,
                            column_length[2], employee_dob_str, 
                            column_length[3], employee_age, 
                            column_length[4], ((employee[i - lower_limit].gender == 'm') ? "Male" : "Female"), 
                            column_length[5], employee[i - lower_limit].qualification, 
                            column_length[6], employee[i - lower_limit].job_role);
                    results++;
                    }
            }
            printf("+-%.*s---%.*s---%.*s---%.*s---%.*s---%.*s---%.*s---%.*s-+\n",
                    index_len, sep_fill,
                    column_length[0], sep_fill,
                    column_length[1], sep_fill,
                    column_length[2], sep_fill,
                    column_length[3], sep_fill,
                    column_length[4], sep_fill,
                    column_length[5], sep_fill,
                    column_length[6], sep_fill);
            if (results > 0) {
                printf("\x1b[7m[ Displaying %d results | %d - %d | from %lld entries | file: \"%s\" ]\x1b[0m \nCommands:\x1b[2m u / update, x / exit, f / filter, o / overwrite, a / append, del / delete, expt / export, s / save\x1b[0m\n", results, lower_limit, upper_limit, count, filename);
            } else {
                printf("\x1b[7m[ No results found | %d - %d | from %lld entries | file: \"%s\" ]\x1b[0m \nCommands:\x1b[2m u / update, x / exit, f / filter, o / overwrite, a / append, del / delete, expt / export, s / save\x1b[0m\n", lower_limit, upper_limit, count, filename);
            }
            change_screen = false;
        }
        bool prompt = true;
        while (prompt) {
            int arg_count = -1;
            char **cmd_parsed = NULL;
            while (arg_count <= 0) {
                char *user_input;
                while ((user_input = get_string("\x1b[1;33m\x1b[7m %s >> \x1b[0m ", filename)) == NULL) {}
                cmd_parsed = parse_command(user_input, &arg_count);
                #ifdef _WIN32
                release_string(user_input);
                #else
                if (user_input[0] != '\0') { 
                    add_to_history(user_input, 20U);
                } else  {
                    release_string(user_input);
                }
                #endif
                
                if (arg_count == 0 && cmd_parsed != NULL) {
                    free_string_array(cmd_parsed, 0);
                    cmd_parsed = NULL;
                }
            }
            char *cmd_av_root[] = {"x", "exit", "f", "filter", "u", "update", "o", "overwrite", "a", "append", "del", "delete", "expt", "export", "s", "save"};
            /* bool *mode[] = {&ESC, &ctrl_f, &ctrl_u, &ctrl_o, &ctrl_a, &ctrl_d, &ctrl_e};
             cmd_av_root pairs map to MODE_* bits in order: pair i/2 sets bit (i/2) 
            */
            for (int i=0; (size_t)i < sizeof(cmd_av_root)/sizeof(cmd_av_root[0]); i+=2) {
                if (arg_count == 1 && (strcmp(cmd_parsed[0], cmd_av_root[i]) == 0 || strcmp(cmd_parsed[0], cmd_av_root[i+1]) == 0)) {
                    mode |= 1u << (i/2);
                    prompt = false;
                    break;
                } else if (arg_count > 1 && (strcmp(cmd_parsed[0], cmd_av_root[i]) == 0 || strcmp(cmd_parsed[0], cmd_av_root[i+1]) == 0)) {
                    if (i < 2 /*exit*/) {
                        break;
                    } else if (i < 4 /*filter*/) {
                        if (arg_count > 15) {
                            fprintf(stderr, "\x1b[1;31mToo many arguments, maximum 7 arguments are allowed: {\"-name [arg]\", \"-phone [arg]\", \"-qual [arg]\", \"-job [arg]\", \"-dob [arg]\", \"-gender [arg]\", \"-age [arg]\"}.\x1b[0m\n");
                            continue;
                        }
                        int exec_result = 404;
                        if ((exec_result = execute_command(&filter, cmd_parsed, arg_count, &filter_age)) != 0) {
                            if (exec_result == 3) {
                                fprintf(stderr, "Use values between (0, 150) \x1b[0m \x1b[1;33mUse '0' for resetting filter. \x1b[0m\n");
                            }
                            if (exec_result == 4) {
                                fprintf(stderr, "Use a valid date for filtering. \x1b[1;33mUse 'All' for resetting filter. \x1b[0m\n");
                            }
                            char *tmp = filter.name;
                            filter.name = NULL;
                            release_string(tmp);
                            tmp = filter.phone_no;
                            filter.phone_no = NULL;
                            release_string(tmp);
                            tmp = filter.qualification;
                            filter.qualification = NULL;
                            release_string(tmp);
                            tmp = filter.job_role;
                            filter.job_role = NULL;
                            release_string(tmp);
                            tmp = NULL;
                            filter_age = 0;
                            filter.birthdate = (date_t){0};
                            filter.gender = 0;
                            fprintf(stderr, "\x1b[1;33mWARNING! Previous filters have been reset.\x1b[0m\n");
                            break;
                        }
                        prompt = false;
                        change_screen = true;
                        break;
                    } else if (i < 6 /*update*/) {
                        int old_lower_limit = lower_limit;
                        int old_upper_limit = upper_limit;
                        if (arg_count == 5) {
                            int l_pos, u_pos;
                            if (strcmp(cmd_parsed[1], "-l") == 0 && strcmp(cmd_parsed[3], "-u") == 0) {
                                l_pos = 1; u_pos = 3;
                            } else if (strcmp(cmd_parsed[3], "-l") == 0 && strcmp(cmd_parsed[1], "-u") == 0) {
                                l_pos = 3; u_pos = 1;
                            } else {
                                fprintf(stderr, "\x1b[1;31mSyntax Error.\x1b[1;33m Use formatting: \"update -l [arg] -u [arg]\" or \"u -u [arg] -l [arg]\" \x1b[0m\n");
                                break;
                            }
                            bool def_setting_l = false;
                            bool def_setting_u = false;
                            if (strcmp(cmd_parsed[l_pos+1], "default") == 0 || strcmp(cmd_parsed[l_pos+1], "dflt") == 0) {
                                def_setting_l = true;
                            } 
                            if (strcmp(cmd_parsed[u_pos+1], "default") == 0 || strcmp(cmd_parsed[u_pos+1], "dflt") == 0) {
                                def_setting_u = true;
                            }
                            if (def_setting_l && def_setting_u) {
                                upper_limit = default_lim;
                                if (upper_limit > (int)count) {
                                    upper_limit = (int)count;
                                }
                                lower_limit = 0;
                                prompt = false;
                                change_screen = true;
                                if ((old_lower_limit != lower_limit || old_upper_limit != upper_limit)) {
                                    release_profile_data(&employee, old_upper_limit - old_lower_limit);
                                    free_string_array(cmd_parsed, arg_count);
                                    cmd_parsed = NULL;
                                    arg_count = 0;
                                    employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);
                                }
                                break;
                            } else if (def_setting_l && is_p_int(cmd_parsed[u_pos+1], 10)) {
                                int tmp = (int)strtoll(cmd_parsed[u_pos+1], NULL, 10);
                                if (tmp > MEMORY_LOAD_LIMIT) {
                                    fprintf(stderr, "\x1b[1;31mCannot load more than %d records at once.\x1b[0m\n", MEMORY_LOAD_LIMIT);
                                    break;
                                }
                                if (tmp <= (int)count && 0 <= tmp) {
                                    upper_limit = tmp;
                                    lower_limit = 0;
                                    prompt = false;
                                    change_screen = true;
                                    if ((old_lower_limit != lower_limit || old_upper_limit != upper_limit)) {
                                        release_profile_data(&employee, old_upper_limit - old_lower_limit);
                                        free_string_array(cmd_parsed, arg_count);
                                        cmd_parsed = NULL;
                                        arg_count = 0;
                                        employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);
                                    }
                                    break;
                                } else {
                                    fprintf(stderr, "\x1b[1;31mArgument for command \"(u / update) -u\": %s is not in valid range (0, %d).\x1b[0m\n", cmd_parsed[u_pos+1], (int)count);
                                    break;
                                }
                            } else if (def_setting_u && is_p_int(cmd_parsed[l_pos+1], 10)) {
                                int tmp = (int)strtoll(cmd_parsed[l_pos+1], NULL, 10);
                                if (tmp <= (int)count && 0 <= tmp) {
                                    upper_limit = (tmp + default_lim);
                                    if (upper_limit > (int)count) { 
                                        upper_limit = (int)count;
                                    }
                                    lower_limit = tmp;
                                    prompt = false;
                                    change_screen = true;
                                    if ((old_lower_limit != lower_limit || old_upper_limit != upper_limit)) {
                                        release_profile_data(&employee, old_upper_limit - old_lower_limit);
                                        free_string_array(cmd_parsed, arg_count);
                                        cmd_parsed = NULL;
                                        arg_count = 0;
                                        employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);
                                    }
                                    break;
                                } else {
                                    fprintf(stderr, "\x1b[1;31mArgument for command \"(u / update) -l\": %s is not in valid range (0, %d).\x1b[0m\n", cmd_parsed[l_pos+1], (int)count);
                                    break;
                                }
                            } else if (is_p_int(cmd_parsed[l_pos+1], 10) && is_p_int(cmd_parsed[u_pos+1], 10)) {
                                int tmp_l = (int)strtoll(cmd_parsed[l_pos+1], NULL, 10);
                                int tmp_u = (int)strtoll(cmd_parsed[u_pos+1], NULL, 10);
                                if (tmp_u - tmp_l > MEMORY_LOAD_LIMIT) {
                                    fprintf(stderr, "\x1b[1;31mCannot load more than %d records at once.\x1b[0m\n", MEMORY_LOAD_LIMIT);
                                    break;
                                }
                                if (0 <= tmp_l && tmp_l <= tmp_u && tmp_u <= (int)count) {
                                    upper_limit = tmp_u;
                                    lower_limit = tmp_l;
                                    prompt = false;
                                    change_screen = true;
                                    if ((old_lower_limit != lower_limit || old_upper_limit != upper_limit)) {
                                        release_profile_data(&employee, old_upper_limit - old_lower_limit);
                                        free_string_array(cmd_parsed, arg_count);
                                        cmd_parsed = NULL;
                                        arg_count = 0;
                                        employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);
                                    }
                                    break;                                    
                                } else {
                                    fprintf(stderr, "\x1b[1;31mArguments for upper and lower limits are invalid. \n\x1b[1;33mArguments must satisfy: {0 <= (lower) %d <= (upper) %d <= (record count) %d}\x1b[0m\n", tmp_l, tmp_u, (int)count);
                                    break;
                                }
                            } else {
                                fprintf(stderr, "\x1b[1;31mThe only valid arguments are: default, dflt, \"\", or int in valid range for this file '%s' (%d,%d).\x1b[0m\n", filename, 0, (int)count);
                                break;
                            }
                        } else if (arg_count == 3) {
                            bool arg_lower = false;
                            bool arg_upper = false;
                            if (strcmp(cmd_parsed[1], "-l") == 0) {
                                arg_lower = true;
                            } else if (strcmp(cmd_parsed[1], "-u") == 0) {
                                arg_upper = true;
                            } else {
                                fprintf(stderr, "\x1b[1;31mInvalid Argument.\x1b[1;33mThe only valid arguments for \"update / u\" are: '-l [arg]' (for lower limit) or '-u [arg]' (for upper limit).\x1b[0m\n");
                                break;
                            }
                            if (strcmp(cmd_parsed[2], "default") == 0 || strcmp(cmd_parsed[2], "dflt") == 0) {
                                if (arg_lower) {
                                    lower_limit = 0;
                                } else {
                                    upper_limit = default_lim;
                                    if (upper_limit > (int)count) {
                                        upper_limit = (int)count;
                                    }
                                }
                                prompt = false;
                                change_screen = true;
                                if ((old_lower_limit != lower_limit || old_upper_limit != upper_limit)) {
                                    release_profile_data(&employee, old_upper_limit - old_lower_limit);
                                    free_string_array(cmd_parsed, arg_count);
                                    cmd_parsed = NULL;
                                    arg_count = 0;
                                    employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);
                                }
                                break;
                            }
                            if (arg_lower && is_p_int(cmd_parsed[2], 10)) {
                                int tmp = (int)strtoll(cmd_parsed[2], NULL, 10);
                                if (0 <= tmp && upper_limit - tmp > MEMORY_LOAD_LIMIT) {
                                    fprintf(stderr, "\x1b[1;31mCannot load more than %d records at once.\x1b[0m\n", MEMORY_LOAD_LIMIT);
                                    break;
                                }
                                if (tmp <= upper_limit && 0 <= tmp) {
                                    lower_limit = tmp;
                                    prompt = false;
                                    change_screen = true;
                                    if ((old_lower_limit != lower_limit || old_upper_limit != upper_limit)) {
                                        release_profile_data(&employee, old_upper_limit - old_lower_limit);
                                        free_string_array(cmd_parsed, arg_count);
                                        cmd_parsed = NULL;
                                        arg_count = 0;
                                        employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);
                                    }
                                    break;
                                } else {
                                    fprintf(stderr, "\x1b[1;31mArgument for command \"(u / update) -l\": %s is not in valid range (0, %d).\x1b[0m\n", cmd_parsed[2], upper_limit);
                                    break;
                                }
                            } else if (arg_upper && is_p_int(cmd_parsed[2], 10)) {
                                int tmp = (int)strtoll(cmd_parsed[2], NULL, 10);
                                if (lower_limit <= tmp && tmp - lower_limit > MEMORY_LOAD_LIMIT) {
                                    fprintf(stderr, "\x1b[1;31mCannot load more than %d records at once.\x1b[0m\n", MEMORY_LOAD_LIMIT);
                                    break;
                                }
                                if (tmp <= (int)count && lower_limit <= tmp) {
                                    upper_limit = tmp;
                                    prompt = false;
                                    change_screen = true;
                                    if ((old_lower_limit != lower_limit || old_upper_limit != upper_limit)) {
                                        release_profile_data(&employee, old_upper_limit - old_lower_limit);
                                        free_string_array(cmd_parsed, arg_count);
                                        cmd_parsed = NULL;
                                        arg_count = 0;
                                        employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);
                                    }
                                    break;
                                } else {
                                    fprintf(stderr, "\x1b[1;31mArgument for command \"(u / update) -u\": %s is not in valid range (%d, %d).\x1b[0m\n", cmd_parsed[2], lower_limit, (int)count);
                                    break;
                                }
                            } else {
                                fprintf(stderr, "\x1b[1;31mThe only valid arguments are: default, dflt, \"\", or int in valid range for this file '%s' (%d,%d).\x1b[0m\n", filename, 0, (int)count);
                                break;
                            }
                        }
                    } else if (i < 8 /*overwrite*/) {
                        bool valid_record_spec = false;
                        int tmp = -1;
                        count = get_profile_count(filename);
                        if (count < 0) {
                            prompt = false;
                            break;
                        }
                        if (is_p_int(cmd_parsed[1], 10)) {
                            if ((tmp = (int)strtoll(cmd_parsed[1], NULL, 10)) < (int)count && tmp >= 0) {
                                valid_record_spec = true;
                            }
                        }
                        if (!valid_record_spec) {
                            fprintf(stderr, "\x1b[1;31mValid Record not specified. '%s' must be an integer in range (0, %lld).\x1b[0m\n", cmd_parsed[1], count - 1);
                            break;
                        }
                        if (arg_count == 2) {
                            dynamic_overwrite = tmp;
                            prompt = false;
                            mode |= MODE_O;
                            break;
                        }
                        if (arg_count > 14) {
                            fprintf(stderr, "\x1b[1;31mToo many arguments, maximum 6 arguments are allowed: {\"-name [arg]\", \"-phone [arg]\", \"-qual [arg]\", \"-job [arg]\", \"-dob [arg]\", \"-gender [arg]\"}.\x1b[0m\n");
                            break;
                        }
                        profile modif_flds = {NULL, NULL, NULL, NULL, {0}, 0};
                        int resulting_age = 0;
                        profile *existing = retrieve_profile_data(filename, tmp, tmp+1);
                        int exec_result = execute_command(&modif_flds, cmd_parsed+1, arg_count - 1, NULL);
                        if (exec_result != 0 || ((modif_flds.birthdate.day != 0 || modif_flds.birthdate.month != 0 || modif_flds.birthdate.year != 0) && ((resulting_age = get_age(modif_flds.birthdate)) < 16 || resulting_age > 150))) {
                            if (exec_result == 4 || (exec_result == 0 && (resulting_age < 16 || resulting_age > 150))) {
                                fprintf(stderr, "\x1b[1;31mInvalid date of birth:\x1b[1;33m Select a valid date of birth. The resulting age of the new record should be in range (16, 150).\x1b[0m\n");
                            }
                            release_string(modif_flds.name);
                            modif_flds.name = NULL;
                            release_string(modif_flds.phone_no);
                            modif_flds.phone_no = NULL;
                            release_string(modif_flds.qualification);
                            modif_flds.qualification = NULL;
                            release_string(modif_flds.job_role);
                            modif_flds.job_role = NULL;
                            modif_flds.birthdate = (date_t){0};
                            release_profile_data(&existing, 1);
                            break;
                        }
                        profile to_test = existing[0];
                        if (modif_flds.birthdate.day != 0 || modif_flds.birthdate.month != 0 || modif_flds.birthdate.year != 0) 
                        {
                            to_test.birthdate = modif_flds.birthdate;
                        }
                        if (modif_flds.name != NULL)            {to_test.name = modif_flds.name;}
                        if (modif_flds.phone_no != NULL)        {to_test.phone_no = modif_flds.phone_no;}
                        if (modif_flds.qualification != NULL)   {to_test.qualification = modif_flds.qualification;}
                        if (modif_flds.job_role != NULL)        {to_test.job_role = modif_flds.job_role;}
                        if (modif_flds.gender != 0)             {to_test.gender = modif_flds.gender;}

                        bool name_invalid =  (modif_flds.name != NULL && strlen(modif_flds.name) > MAX_PROFILE_FIELD_LENGTH);
                        bool phone_invalid = (modif_flds.phone_no != NULL && strlen(modif_flds.phone_no) > MAX_PROFILE_FIELD_LENGTH);
                        bool qual_invalid =  (modif_flds.qualification != NULL && strlen(modif_flds.qualification) > MAX_PROFILE_FIELD_LENGTH);
                        bool job_invalid =   (modif_flds.job_role != NULL && strlen(modif_flds.job_role) > MAX_PROFILE_FIELD_LENGTH);
                        
                        int record_no = 0;
                        bool record_read = true;
                        bool record_match = exists_profile_data(to_test, filename, &record_read, &record_no, tmp);
                        release_profile_data(&existing, 1);
                        if (record_no == -1 || record_no == -2 || (!record_read && record_no < 0)) {
                            if (record_no == -1 || record_no == -2) {
                                count = record_no;
                            } else {
                                fprintf(stderr, "\x1b[1;31mFailed to check if overwrite request matches any records in file: '%s'. File potentially corrupted\x1b[0m\n", filename); 
                            }
                            release_string(modif_flds.name);          modif_flds.name = NULL;
                            release_string(modif_flds.phone_no);      modif_flds.phone_no = NULL;
                            release_string(modif_flds.qualification); modif_flds.qualification = NULL;
                            release_string(modif_flds.job_role);      modif_flds.job_role = NULL;
                            modif_flds.birthdate = (date_t){0};
                            prompt = false;
                            break;
                        }
                        if (record_match) {
                            fprintf(stderr, "\x1b[1;31mCannot modify - request matches existing record: Record #%d in this file: '%s'.\x1b[0m\n", record_no, filename);
                            release_string(modif_flds.name);        
                            modif_flds.name = NULL;
                            release_string(modif_flds.phone_no);    
                            modif_flds.phone_no = NULL;
                            release_string(modif_flds.qualification); 
                            modif_flds.qualification = NULL;
                            release_string(modif_flds.job_role);    
                            modif_flds.job_role = NULL;
                            modif_flds.birthdate = (date_t){0};
                            break;
                        } else if (name_invalid || phone_invalid || qual_invalid || job_invalid) {
                            fprintf(stderr, "\x1b[1;31mCannot modify - the following field(s): (");
                            if (name_invalid)       {fprintf(stderr, " -name");} 
                            if (phone_invalid)      {fprintf(stderr, " -phone");}
                            if (qual_invalid)       {fprintf(stderr, " -qual");}
                            if (job_invalid)        {fprintf(stderr, " -job");}
                            fprintf(stderr ,") exceed maximum length (%llu characters).\x1b[0m\n", MAX_PROFILE_FIELD_LENGTH);
                            release_string(modif_flds.name);        
                            modif_flds.name = NULL;
                            release_string(modif_flds.phone_no);    
                            modif_flds.phone_no = NULL;
                            release_string(modif_flds.qualification); 
                            modif_flds.qualification = NULL;
                            release_string(modif_flds.job_role);    
                            modif_flds.job_role = NULL;
                            modif_flds.birthdate = (date_t){0};
                            break;
                        }
                        release_profile_data(&employee, upper_limit - lower_limit);
                        bool file_ok = true;
                        if (overwrite_profile_data(filename, &file_ok, tmp, &modif_flds) && file_ok) {
                            change_screen = true;
                            prompt = false;
                        } else if (!file_ok) {
                            change_screen = false;
                            prompt = false;
                        }
                        release_string(modif_flds.name);
                        modif_flds.name = NULL;
                        release_string(modif_flds.phone_no);
                        modif_flds.phone_no = NULL;
                        release_string(modif_flds.qualification);
                        modif_flds.qualification = NULL;
                        release_string(modif_flds.job_role);
                        modif_flds.job_role = NULL;
                        modif_flds.birthdate = (date_t){0};
                        free_string_array(cmd_parsed, arg_count);
                        cmd_parsed = NULL;
                        arg_count = 0; 
                        employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);
                        break;
                    } else if (i < 10 /*append*/) {
                        if ((count = get_profile_count(filename)) == MAX_PROFILE_RECORDS) {
                            fprintf(stderr, "\x1b[1;31mCannot append: maximum record count (%lld) reached.\x1b[0m\n", MAX_PROFILE_RECORDS);
                            break;
                        } else if (count < 0) {
                            prompt = false;
                            break;
                        }
                        if (arg_count > 13) {
                            fprintf(stderr, "\x1b[1;31mToo many arguments, maximum 6 arguments are allowed: {\"-name [arg]\", \"-phone [arg]\", \"-qual [arg]\", \"-job [arg]\", \"-dob [arg]\", \"-gender [arg]\"}.\x1b[0m\n");
                            break;
                        }
                        if (strcmp(cmd_parsed[1], "-csv") == 0) {
                            unsigned char repeat_ignore = 0;
                            if (arg_count == 4 || arg_count == 5) {
                                if (strcmp(cmd_parsed[3], "-match_ignore") == 0) {
                                    repeat_ignore |= 0b1;    
                                }
                                if (strcmp(cmd_parsed[3], "-silently_continue") == 0) {
                                    repeat_ignore |= 0b10;
                                }
                                if (arg_count == 5 && strcmp(cmd_parsed[4], "-match_ignore") == 0) {
                                    repeat_ignore |= 0b1;
                                }
                                if (arg_count == 5 && strcmp(cmd_parsed[4], "-silently_continue") == 0) {
                                    repeat_ignore |= 0b10;
                                }
                            }
                            if (arg_count != 3 && !repeat_ignore) {
                                fprintf(stderr, "\x1b[1;31mMissing or Exceeding Arguments for filename. \x1b[1;33mUse: append -csv [filename.csv]\x1b[0m\n");
                                break;
                            }
                            profile *csv_profiles = NULL;
                            int csv_count = 0;
                            int batch_count = 0;
                            long long csv_checkpoint = 0;
                            bool csv_appended = false;
                            fseek_64bit(lock_fp, 0, SEEK_END);
                            long long lock_file_checkpoint = ftell_64bit(lock_fp);
                            if ((count = get_profile_count(filename)) < 0 || lock_file_checkpoint < 0) {
                                break;
                            }
                            uint32_t prev_count = (uint32_t)count;
                            fseek_64bit(lock_fp, 0, SEEK_SET);
                            bool csv_valid = true;
                            while (!csv_appended && valid_csv_data(cmd_parsed[2], &csv_profiles, &csv_count, CSV_IMPORT_BATCH, &csv_checkpoint)) {
                                if (csv_count == 0) {
                                    release_profile_data(&csv_profiles, csv_count);
                                    break;
                                }
                                if ((long long)csv_count > MAX_PROFILE_RECORDS - count) {
                                    fprintf(stderr, "\x1b[1;31mCSV contains too many records. Available space: %lld.\x1b[0m\n", MAX_PROFILE_RECORDS - count);
                                    release_profile_data(&csv_profiles, csv_count);
                                    break;
                                }
                                int err_offset = 0;
                                int curr_count = csv_count;
                                for (int j = 0; j < csv_count; j++) {
                                    int record_no = 0;
                                    bool record_read = true;
                                    bool record_match = exists_profile_data(csv_profiles[j], filename, &record_read, &record_no, -1);

                                    if (record_no == -1 || record_no == -2 || (!record_read && record_no < 0)) {
                                        fprintf(stderr, "\x1b[1;31mFailed to check CSV entry #%d against the database.\x1b[0m\n", (batch_count * CSV_IMPORT_BATCH) + j + 1);
                                        csv_valid = false;
                                        break;
                                    }
                                    if ((repeat_ignore & 0b1) && record_match) {
                                        if (!(repeat_ignore & 0b10)) {
                                            fprintf(stderr, "\x1b[1;33mWarning! Match Ignored: CSV #%d matches DB #%d.\x1b[0m\n", (batch_count * CSV_IMPORT_BATCH) + j + err_offset + 1, record_no);
                                        }
                                        release_string(csv_profiles[j].name);
                                        release_string(csv_profiles[j].phone_no);
                                        release_string(csv_profiles[j].qualification);
                                        release_string(csv_profiles[j].job_role);
                                        for (size_t k = (size_t)j; k < (size_t)csv_count - 1; k++) {
                                            csv_profiles[k] = csv_profiles[k + 1];
                                        }
                                        csv_count--;
                                        j--;
                                        err_offset++;
                                    } else if (record_match) {
                                        fprintf(stderr, "\x1b[1;31mCannot Append: \x1b[1;33mCSV entry #%d matches existing database record #%d.\x1b[0m\n", (batch_count * CSV_IMPORT_BATCH) + j + 1, record_no);
                                        if (repeat_ignore & 0b10) {
                                            csv_valid = false;
                                            break;
                                        }
                                        csv_valid = false;
                                    }
                                }
                                if (csv_valid && append_profile_data(csv_profiles, (size_t)csv_count)) {
                                    release_profile_data(&employee, upper_limit - lower_limit);
                                    count += csv_count;
                                    upper_limit = (int)count;
                                    if (upper_limit - lower_limit > default_lim) {
                                        lower_limit = upper_limit - default_lim;
                                    }
                                    employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);
                                    csv_appended = (curr_count < CSV_IMPORT_BATCH);
                                    prompt = false;
                                    change_screen = true;
                                } else if (csv_valid) {
                                    fprintf(stderr, "\x1b[1;31mFailed to append CSV records to '%s'.\x1b[0m\n", filename);
                                    csv_valid = false;
                                }
                                release_profile_data(&csv_profiles, csv_count);
                                if (!csv_valid) {
                                    fseek_64bit(lock_fp, 0, SEEK_SET);
                                    if (fwrite(&prev_count, sizeof(prev_count), 1, lock_fp) == 1 && fflush(lock_fp) == 0 && ftruncate_64bit(fileno(lock_fp), lock_file_checkpoint) == 0) {
                                        release_profile_data(&employee, upper_limit - lower_limit);
                                        release_previous_hash();
                                        count = (long long)prev_count;
                                        upper_limit = (int)count;
                                        if ((lower_limit > upper_limit && upper_limit >= default_lim) || upper_limit - lower_limit > default_lim) {
                                            lower_limit = upper_limit - default_lim;
                                        } else if (lower_limit > upper_limit) {
                                            lower_limit = 0;
                                        }
                                        employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);
                                    } else {
                                        fprintf(stderr, "\x1b[1;31mFailed to roll back CSV import. File may be corrupted.\x1b[0m\n");
                                    }
                                    fseek_64bit(lock_fp, 0, SEEK_SET);
                                    break;
                                }
                                batch_count++;
                            }
                            break;
                        }
                        int exec_result = execute_command(&append, cmd_parsed, arg_count, NULL);
                        int resulting_age = get_age(append.birthdate);
                        if (exec_result == 4 || ((append.birthdate.day != 0 || append.birthdate.month != 0 || append.birthdate.year != 0) && (resulting_age < 16 || resulting_age > 150))) {
                            fprintf(stderr, "\x1b[1;31mInvalid date of birth:\x1b[1;33m Select a valid date of birth. The resulting age should be in range (16, 150) for successful modification.\x1b[0m\n");
                        } else if (exec_result == 0 && append.name != NULL && append.phone_no != NULL && append.qualification != NULL && append.job_role != NULL && (append.birthdate.day != 0 || append.birthdate.month != 0 || append.birthdate.year != 0) && append.gender != 0) {
                            bool name_invalid = (strlen(append.name) > MAX_PROFILE_FIELD_LENGTH);
                            bool phone_invalid = (strlen(append.phone_no) > MAX_PROFILE_FIELD_LENGTH);
                            bool qual_invalid = (strlen(append.qualification) > MAX_PROFILE_FIELD_LENGTH);
                            bool job_invalid = (strlen(append.job_role) > MAX_PROFILE_FIELD_LENGTH);
                            
                            int record_no = 0;
                            bool record_read = true;
                            bool record_match = exists_profile_data(append, filename, &record_read, &record_no, -1);
                            if (record_no == -1 || record_no == -2 || (!record_read && record_no < 0)) {
                                if (record_no == -1 || record_no == -2) {
                                    count = record_no;
                                } else {
                                    fprintf(stderr, "\x1b[1;31mFailed to check if append request matches any records in file: '%s'. File potentially corrupted\x1b[0m\n", filename); 
                                }
                                release_string(append.name);          append.name = NULL;
                                release_string(append.phone_no);      append.phone_no = NULL;
                                release_string(append.qualification); append.qualification = NULL;
                                release_string(append.job_role);      append.job_role = NULL;
                                append.birthdate = (date_t){0};
                                append.gender = 0;
                                prompt = false;
                                break;
                            }
                            if (record_match) {
                                fprintf(stderr, "\x1b[1;31mCannot append - request matches existing record: Record #%d in this file: '%s'.\x1b[0m\n", record_no, filename);
                            } else if (name_invalid || phone_invalid || qual_invalid || job_invalid) {
                                fprintf(stderr, "\x1b[1;31mCannot append - the following field(s): ");
                                if (name_invalid)       {fprintf(stderr, "\n -name %s", append.name);} 
                                if (phone_invalid)      {fprintf(stderr, "\n -phone %s", append.phone_no);}
                                if (qual_invalid)       {fprintf(stderr, "\n -qual %s", append.qualification);}
                                if (job_invalid)        {fprintf(stderr, "\n -job %s", append.job_role);}
                                fprintf(stderr ,"\n exceed maximum length (%llu characters).\x1b[0m\n", MAX_PROFILE_FIELD_LENGTH);
                            } else if (append_profile_data(&append, 1)) {

                                release_profile_data(&employee, upper_limit - lower_limit);

                                release_string(append.name);          append.name = NULL;
                                release_string(append.phone_no);      append.phone_no = NULL;
                                release_string(append.qualification); append.qualification = NULL;
                                release_string(append.job_role);      append.job_role = NULL;
                                append.birthdate = (date_t){0};
                                append.gender = 0;

                                free_string_array(cmd_parsed, arg_count);
                                cmd_parsed = NULL;
                                arg_count = 0;

                                count++;
                                
                                upper_limit = (int)count;
                                if (upper_limit - lower_limit > default_lim) {
                                    lower_limit = upper_limit - default_lim;
                                }

                                employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);

                                prompt = false;
                                change_screen = true;
                                break;
                            } else {
                                fprintf(stderr, "\x1b[1;31mFailed to append data to the file: '%s'.\x1b[0m\n", filename);
                            }
                        } else if (exec_result == 0) {
                                fprintf(stderr, "\x1b[1;33mCannot append with missing data. Missing fields: (\x1b[0m");
                                if (append.name == NULL)            {fprintf(stderr, " -name [arg]");}
                                if (append.phone_no == NULL)        {fprintf(stderr, " -phone [arg]");}
                                if (append.qualification == NULL)   {fprintf(stderr, " -qual [arg]");}
                                if (append.job_role == NULL)        {fprintf(stderr, " -job [arg]");}
                                if (append.birthdate.day == 0 && append.birthdate.month == 0 && append.birthdate.year == 0)              
                                {
                                    fprintf(stderr, " -dob [arg]");
                                }
                                if (append.gender == 0)             {fprintf(stderr, " -gender [arg]");}
                                fprintf(stderr, "\x1b[1;33m ).\x1b[0m\n");
                        }
                        release_string(append.name);          append.name = NULL;
                        release_string(append.phone_no);      append.phone_no = NULL;
                        release_string(append.qualification); append.qualification = NULL;
                        release_string(append.job_role);      append.job_role = NULL;
                        append.birthdate = (date_t){0};
                        append.gender = 0;
                        break;
                    } else if (i < 12 /*del*/) {
                        enum { DEL_NONE = 0, DEL_ONE, DEL_RANGE, DEL_SHOWN };
                        unsigned char del_mode = DEL_NONE;
                        int index = INT_MAX;
                        int lower = INT_MIN; int upper = INT_MAX;
                        count = get_profile_count(filename);
                        if (count < 0 || lower_limit > count || upper_limit > count) {
                            const char *error = (count == -1) ? "open" : "read";
                            if (count < 0) {
                                fprintf(stderr, "\x1b[1;31mUnable to %s file: '%s'. File may be corrupted.\x1b[0m\n", error, filename);
                            } else if (lower_limit > count || upper_limit > count) {
                                fprintf(stderr, "\x1b[1;31mDisplayed results are of a stale file, the file: '%s' may have been modified since.\x1b[0m\n", filename);
                                release_profile_data(&employee, upper_limit - lower_limit);
                                lower_limit = 0;
                                upper_limit = default_lim;
                                if (upper_limit > (int)count) {
                                    upper_limit = (int)count;
                                }
                                employee = retrieve_profile_data(filename, 0, (size_t)upper_limit);
                                change_screen = true;
                            }
                            prompt = false;
                            break;
                        }
                        if (arg_count == 3 && strcmp(cmd_parsed[1], "-l") == 0 && is_p_int(cmd_parsed[2], 10)) {
                            if ((index = (int)strtoll(cmd_parsed[2], NULL, 10)) >= (int)count) {
                                fprintf(stderr, "\x1b[1;31mSelected Argument for index deletion: \"-l %d\" exceeds max entries '%lld' on file: '%s'", index, count, filename);
                                break;
                            }
                            del_mode = DEL_ONE;
                        } else if (arg_count == 5 && strcmp(cmd_parsed[1], "-l") == 0 && is_p_int(cmd_parsed[2], 10) && strcmp(cmd_parsed[3], "-u") == 0 && is_p_int(cmd_parsed[4], 10)) {
                            lower = (int)strtoll(cmd_parsed[2], NULL, 10);
                            upper = (int)strtoll(cmd_parsed[4], NULL, 10);
                            if (!(lower >= 0 && upper >= lower && (int)count >= upper)) {
                                fprintf(stderr, "\x1b[1;31mInvalid range for deletion: \"-l %d -u %d\". \n\x1b[1;33mFor the current file: '%s', arguments must satisfy: (0 <= %d < %d <= %lld).\x1b[0m\n", lower, upper, filename, lower, upper, count);
                                break;
                            }
                            if (upper == lower) {
                                fprintf(stderr, "\x1b[1;33mWarning! You did not specify a range. There are no entries in range [%d,%d).\x1b[0m\n", lower, upper);
                                break;
                            } else {
                                del_mode = DEL_RANGE;
                            }
                        } else if (arg_count == 2 && strcmp(cmd_parsed[1], "-displayed") == 0) {
                            if (results == 0) {
                                fprintf(stderr, "\x1b[1;33mWarning! No results are currently displayed. Either select a valid range or change filters.\x1b[0m\n");
                                break;                                
                            }
                            del_mode = DEL_SHOWN;
                        }
                        long long new_count = count;
                        if (!del_mode) {
                            fprintf(stderr, "\x1b[1;31mThe only valid arguments for \"del / delete\" are: (\"-l [arg]\", \"-l [arg] -u [arg]\" and \"-displayed\").\x1b[0m\n");
                            break;
                        }
                        if (del_mode == DEL_ONE) {
                            int range_set[] = {index};
                            char *keep_curr = NULL;
                            while ((keep_curr = get_string("\x1b[1;93mAre You Sure you want to delete record #%d? \x1b[2m(This action is irreversible)\x1b[0m [\x1b[1;92mY\x1b[1;93m/\x1b[1;91mN\x1b[1;93m]:\x1b[0m ", index)) == NULL || 
                                    (strcmp(keep_curr, "") != 0 && strcmp(keep_curr, "Y") != 0 && strcmp(keep_curr, "y") != 0 && strcmp(keep_curr, "Yes") != 0 && strcmp(keep_curr, "yes") != 0 && strcmp(keep_curr, "YES") != 0 && 
                                    strcmp(keep_curr, "N") != 0 && strcmp(keep_curr, "n") != 0 && strcmp(keep_curr, "No")  != 0 && strcmp(keep_curr, "no")  != 0 && strcmp(keep_curr, "NO") != 0)) 
                            {
                                release_string(keep_curr);
                                keep_curr = NULL;
                            }
                            bool delete_entries = true;
                            if (keep_curr[0] == 'N' || keep_curr[0] == 'n') {
                                delete_entries = false;
                            }
                            release_string(keep_curr);
                            keep_curr = NULL;
                            if (!delete_entries) {
                                break;
                            }
                            release_profile_data(&employee, upper_limit - lower_limit);
                            new_count--;
                            bool file_ok = true;
                            if (delete_profile_data(filename, &file_ok, range_set, 1) && file_ok) {
                                count = new_count;
                                if (upper_limit > (int)new_count) {
                                    upper_limit = (int)new_count;
                                }
                                if (lower_limit > upper_limit) {
                                    lower_limit = upper_limit;
                                }
                                change_screen = true;
                                prompt = false;
                            } else if (!file_ok) {
                                prompt = false;
                            }
                        } else if (del_mode == DEL_RANGE) {
                            int *range_set = malloc(sizeof(int)*(upper-lower));
                            if (range_set == NULL) {
                                fprintf(stderr, "\x1b[1;31mFailed to allocate memory for deletion operation. Try again.\x1b[0m\n");
                                break;
                            }
                            for (int i = 0; i < upper - lower; i++) {
                                range_set[i] = lower+i;
                            }
                            char *keep_curr = NULL;
                            while ((keep_curr = get_string("\x1b[1;93mAre you sure, you want to delete from record #%d up to record #%d? \x1b[2m(This action is irreversible)\x1b[0m [\x1b[1;92mY\x1b[1;93m/\x1b[1;91mN\x1b[1;93m]:\x1b[0m ", lower, upper-1)) == NULL || 
                                    (strcmp(keep_curr, "") != 0 && strcmp(keep_curr, "Y") != 0 && strcmp(keep_curr, "y") != 0 && strcmp(keep_curr, "Yes") != 0 && strcmp(keep_curr, "yes") != 0 && strcmp(keep_curr, "YES") != 0 && 
                                    strcmp(keep_curr, "N") != 0 && strcmp(keep_curr, "n") != 0 && strcmp(keep_curr, "No")  != 0 && strcmp(keep_curr, "no")  != 0 && strcmp(keep_curr, "NO") != 0)) 
                            {
                                release_string(keep_curr);
                                keep_curr = NULL;
                            }
                            bool delete_entries = true;
                            if (keep_curr[0] == 'N' || keep_curr[0] == 'n') {
                                delete_entries = false;
                            }
                            release_string(keep_curr);
                            keep_curr = NULL;
                            if (!delete_entries) {
                                free(range_set);
                                range_set = NULL;
                                break;
                            }
                            release_profile_data(&employee, upper_limit - lower_limit);
                            new_count -= (long long)(upper - lower);
                            bool file_ok = true;
                            if (delete_profile_data(filename, &file_ok, range_set, upper - lower) && file_ok) {
                                count = new_count;
                                int results = upper - lower;
                                while ((results--) > 0) {
                                    if (lower_limit > 0 && upper_limit > 0) { 
                                        lower_limit--;
                                        upper_limit--;
                                    }
                                }
                                if (upper_limit > (int)new_count) {
                                    upper_limit = (int)new_count;
                                }
                                if (lower_limit > upper_limit) {
                                    lower_limit = upper_limit;
                                }
                                change_screen = true;
                                prompt = false;
                            } else if (!file_ok) {
                                prompt = false;
                            }
                            free(range_set);
                            range_set = NULL;
                        } else /* del_mode == DEL_SHOWN */ {
                            int *range_set = malloc(sizeof(int)*(results));
                            if (range_set == NULL) {
                                fprintf(stderr, "\x1b[1;31mFailed to allocate memory for deletion operation. Try again.\x1b[0m\n");
                                break;
                            }
                            int k = 0;
                            for (int i = lower_limit; i < upper_limit; i++) {
                                if ((filter.name == NULL          || to_lower_strncmp(filter.name, employee[i - lower_limit].name, strlen(filter.name))) && 
                                    (filter.phone_no == NULL      || to_lower_strncmp(filter.phone_no, employee[i - lower_limit].phone_no, strlen(filter.phone_no))) && 
                                    (filter_age == 0              || filter_age == get_age(employee[i - lower_limit].birthdate)) &&
                                    (filter.birthdate.day == 0    || filter.birthdate.day == employee[i - lower_limit].birthdate.day) && 
                                    (filter.birthdate.month == 0  || filter.birthdate.month == employee[i - lower_limit].birthdate.month) &&
                                    (filter.birthdate.year == 0   || filter.birthdate.year == employee[i - lower_limit].birthdate.year) &&  
                                    (filter.gender == 0           || filter.gender == employee[i - lower_limit].gender) && 
                                    (filter.qualification == NULL || to_lower_strncmp(filter.qualification, employee[i - lower_limit].qualification, strlen(filter.qualification))) && 
                                    (filter.job_role == NULL      || to_lower_strncmp(filter.job_role, employee[i - lower_limit].job_role, strlen(filter.job_role)))) 
                                    {
                                        range_set[k++] = i;
                                    }
                            }
                            if (k == 0) {
                                fprintf(stderr, "\x1b[1;33mNo displayed records. Use tags: \"-l [arg]\" or \"-l [arg] -u [arg]\" instead or reapply filter or update.\x1b[0m\n");
                                free(range_set);
                                range_set = NULL;
                                break;
                            }
                            char *keep_curr = NULL;
                            while ((keep_curr = get_string("\x1b[1;93mAre You Sure you want to delete all displayed records? \x1b[2m(This action is irreversible)\x1b[0m [\x1b[1;92mY\x1b[1;93m/\x1b[1;91mN\x1b[1;93m]:\x1b[0m ")) == NULL || 
                                    (strcmp(keep_curr, "") != 0 && !to_lower_strcmp(keep_curr, "y") && !to_lower_strcmp(keep_curr, "yes") && !to_lower_strcmp(keep_curr, "n") && !to_lower_strcmp(keep_curr, "no"))) 
                            {
                                release_string(keep_curr);
                                keep_curr = NULL;
                            }
                            bool delete_entries = true;
                            if (keep_curr[0] == 'N' || keep_curr[0] == 'n') {
                                delete_entries = false;
                            }
                            release_string(keep_curr);
                            keep_curr = NULL;
                            if (!delete_entries) {
                                free(range_set);
                                range_set = NULL;
                                break;
                            }
                            release_profile_data(&employee, upper_limit - lower_limit);
                            new_count -= (long long)results;
                            bool file_ok = true;
                            if (delete_profile_data(filename, &file_ok, range_set, results) && file_ok) {
                                count = new_count;
                                while ((results--) > 0) {
                                    if (lower_limit > 0 && upper_limit > 0) { 
                                        lower_limit--;
                                        upper_limit--;
                                    }
                                }
                                if (upper_limit > (int)new_count) {
                                    upper_limit = (int)new_count;
                                }
                                if (lower_limit > upper_limit) {
                                    lower_limit = upper_limit;
                                }
                                release_string(filter.name);          filter.name = NULL;
                                release_string(filter.phone_no);      filter.phone_no = NULL;
                                release_string(filter.qualification); filter.qualification = NULL;
                                release_string(filter.job_role);      filter.job_role = NULL;
                                filter_age = 0;
                                filter.birthdate = (date_t){0}; 
                                filter.gender = 0; 
                                change_screen = true;
                                prompt = false;
                            } else if (!file_ok) {
                                prompt = false;
                            }
                            free(range_set);
                            range_set = NULL;
                        }
                        free_string_array(cmd_parsed, arg_count);
                        cmd_parsed = NULL;
                        arg_count = 0;
                        employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);
                        break;
                    } else if (i < 14 /*expt*/) {
                        if (arg_count < 4) {
                            fprintf(stderr, "\x1b[1;31mMissing arguments. \x1b[1;33mUse: export (-csv | -txt) <filename> (-l <n> | -l <n> -u <n> | -displayed) \x1b[2m[optional: -max_width]\x1b[0m\n");
                            break;
                        }
                        if (arg_count > 8) {
                            fprintf(stderr, "\x1b[1;31mExceeds maximum argument limit. \x1b[1;33mUse: export (-csv | -txt) <filename> (-l <n> | -l <n> -u <n> | -displayed) \x1b[2m[optional: -max_width]\x1b[0m\n");
                            break;
                        }
                        unsigned char exp_flags = 0;
                        if (strcmp(cmd_parsed[1], "-csv") == 0) {
                            exp_flags = CSV;
                        } else if (strcmp(cmd_parsed[1], "-txt") == 0) {
                            exp_flags = TXT;
                        } else {
                            fprintf(stderr, "\x1b[1;31mInvalid format argument \"%s\". \x1b[1;33mUse \"-csv\" or \"-txt\".\x1b[0m\n", cmd_parsed[1]);
                            break;
                        } 
                        if (strcmp(cmd_parsed[arg_count - 1], "-max_width") == 0) {
                            exp_flags |= MAX_WIDTH;
                        } else if (strcmp(cmd_parsed[arg_count - 1], "-displayed") != 0 && !is_p_int(cmd_parsed[arg_count - 1], 10)) {
                            fprintf(stderr, "\x1b[1;31mInvalid trailing argument: '%s'. \x1b[1;33mDid you mean \"-max_width\"? \x1b[0m\n", cmd_parsed[arg_count - 1]);
                            break;
                        }
                        int sel_count = (exp_flags & MAX_WIDTH)? arg_count - 4 : arg_count - 3;
                        enum { EXP_NONE = 0, EXP_ONE, EXP_RANGE, EXP_SHOWN };
                        unsigned char exp_mode = EXP_NONE;
                        long long exp_index = 0;
                        long long exp_lower = 0; long long exp_upper = 0;

                        if (sel_count == 2 && strcmp(cmd_parsed[3], "-l") == 0 && is_p_int(cmd_parsed[4], 10)) {
                            exp_index = strtoll(cmd_parsed[4], NULL, 10);
                            exp_mode = EXP_ONE;
                        } else if (sel_count == 4 && strcmp(cmd_parsed[3], "-l") == 0 && is_p_int(cmd_parsed[4], 10) && strcmp(cmd_parsed[5], "-u") == 0 && is_p_int(cmd_parsed[6], 10)) {
                            exp_lower = strtoll(cmd_parsed[4], NULL, 10);
                            exp_upper = strtoll(cmd_parsed[6], NULL, 10);
                            exp_mode = EXP_RANGE;
                        } else if (sel_count == 1 && strcmp(cmd_parsed[3], "-displayed") == 0) {
                            exp_mode = EXP_SHOWN;
                        } else {
                            fprintf(stderr, "\x1b[1;31mInvalid selection arguments. \x1b[1;33mUse \"-l <num>\", \"-l <num> -u <num>\" or \"-displayed\".\x1b[0m\n");
                            break;
                        }

                        count = get_profile_count(filename);
                        if (count < 0) {
                            prompt = false;
                            break;
                        }
                        if (count == 0) {
                            fprintf(stderr, "\x1b[1;33mFile has no records. Not possible to export records on an empty file.\x1b[0m\n");
                            break;
                        }

                        int *export_set = NULL;
                        int records = 0;

                        if (exp_mode == EXP_ONE) {
                            if (exp_index >= count) {
                                fprintf(stderr, "\x1b[1;31mSelected record for export: \"-l %lld\" exceeds max entries '%lld' on file: '%s'.\x1b[0m\n", exp_index, count, filename);
                                break;
                            }
                            records = 1;
                            export_set = malloc(sizeof(int) * records);
                            if (export_set == NULL) {
                                fprintf(stderr, "\x1b[1;31mMemory allocation for export failed. Try again.\x1b[0m\n");
                                break;
                            }
                            export_set[0] = (int)exp_index;
                        } else if (exp_mode == EXP_RANGE) {
                            if (!(exp_lower >= 0 && exp_upper >= exp_lower && count >= exp_upper)) {
                                fprintf(stderr, "\x1b[1;31mInvalid range for export: \"-l %lld -u %lld\". \x1b[1;33mFor file: '%s', arguments must satisfy: (0 <= %lld < %lld <= %lld).\x1b[0m\n", exp_lower, exp_upper, filename, exp_lower, exp_upper, count);
                                break;
                            }
                            if (exp_upper == exp_lower) {
                                fprintf(stderr, "\x1b[1;33mWarning! You did not specify a range. There are no entries in range [%lld,%lld).\x1b[0m\n", exp_lower, exp_upper);
                                break;
                            }
                            records = (int)(exp_upper - exp_lower);
                            export_set = malloc(sizeof(int) * records);
                            if (export_set == NULL) {
                                fprintf(stderr, "\x1b[1;31mMemory allocation for export failed. Try again.\x1b[0m\n");
                                break;
                            }
                            for (int q = 0; q < records; q++) {
                                export_set[q] = (int)(exp_lower + q);
                            }
                        } else /* exp_mode == EXP_SHOWN */ { 
                            if (results == 0) {
                                fprintf(stderr, "\x1b[1;33mWarning! No results are currently displayed. Either select a valid range or change filters.\x1b[0m\n");
                                break;
                            }
                            export_set = malloc(sizeof(int) * results);
                            if (export_set == NULL) {
                                fprintf(stderr, "\x1b[1;31mMemory allocation for export failed. Try again.\x1b[0m\n");
                                break;
                            }
                            int k = 0;
                            for (int r = lower_limit; r < upper_limit; r++) {
                                if ((filter.name == NULL          || to_lower_strncmp(filter.name, employee[r - lower_limit].name, strlen(filter.name))) && 
                                    (filter.phone_no == NULL      || to_lower_strncmp(filter.phone_no, employee[r - lower_limit].phone_no, strlen(filter.phone_no))) && 
                                    (filter_age == 0              || filter_age == get_age(employee[r - lower_limit].birthdate)) && 
                                    (filter.birthdate.day == 0    || filter.birthdate.day == employee[r - lower_limit].birthdate.day) && 
                                    (filter.birthdate.month == 0  || filter.birthdate.month == employee[r - lower_limit].birthdate.month) && 
                                    (filter.birthdate.year == 0   || filter.birthdate.year == employee[r - lower_limit].birthdate.year) && 
                                    (filter.gender == 0           || filter.gender == employee[r - lower_limit].gender) && 
                                    (filter.qualification == NULL || to_lower_strncmp(filter.qualification, employee[r - lower_limit].qualification, strlen(filter.qualification))) && 
                                    (filter.job_role == NULL      || to_lower_strncmp(filter.job_role, employee[r - lower_limit].job_role, strlen(filter.job_role))))
                                    {
                                        export_set[k++] = r;
                                    }
                            }
                            if (k == 0) {
                                fprintf(stderr, "\x1b[1;33mNo displayed records. Use tags: \"-l [arg]\" or \"-l [arg] -u [arg]\" instead or reapply filter or update.\x1b[0m\n");
                                free(export_set);
                                export_set = NULL;
                                break;
                            }
                            records = k;
                        }

                        if (export_set[0] >= lower_limit && export_set[records - 1] < upper_limit) {
                            FILE *out_file = fopen(cmd_parsed[2], "w");
                            if (out_file == NULL) {
                                fprintf(stderr, "\x1b[1;31mFailed to create Export File: '%s'. ", cmd_parsed[2]);
                                perror("File Error:");
                                fprintf(stderr, "\x1b[0m");
                                free(export_set);
                                export_set = NULL;
                                break;
                            }
                            int index_len = ((upper_limit > 0)? digit_len(upper_limit - 1, 10) : 1);
                            if (exp_flags & TXT) {
                                fprintf(out_file, "+-%.*s---%.*s---%.*s---%.*s---%.*s---%.*s---%.*s---%.*s-+\n",
                                        index_len, sep_fill,
                                        ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[0]), sep_fill,
                                        ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[1]), sep_fill,
                                        ((exp_flags & MAX_WIDTH)? 18 : column_length[2]), sep_fill,
                                        column_length[3], sep_fill,
                                        column_length[4], sep_fill,
                                        ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[5]), sep_fill,
                                        ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[6]), sep_fill);
                                fprintf(out_file, "| %-*s | %-*s | %*s | %*s | %-*s | %*s | %*s | %*s |\n", 
                                        index_len, "#", 
                                        ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[0]), "NAME", 
                                        ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[1]), "PHONE NO.", 
                                        ((exp_flags & MAX_WIDTH)? 18 : column_length[2]), "DATE OF BIRTH",
                                        column_length[3], "AGE", 
                                        column_length[4], "GENDER", 
                                        ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[5]), "QUALIFICATION", 
                                        ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[6]), "JOB TITLE");
                                fprintf(out_file, "+-%.*s---%.*s---%.*s---%.*s---%.*s---%.*s---%.*s---%.*s-+\n",
                                        index_len, sep_fill,
                                        ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[0]), sep_fill,
                                        ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[1]), sep_fill,
                                        ((exp_flags & MAX_WIDTH)? 18 : column_length[2]), sep_fill,
                                        column_length[3], sep_fill,
                                        column_length[4], sep_fill,
                                        ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[5]), sep_fill,
                                        ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[6]), sep_fill);
                                for (int k = 0; k < records; k++) {
                                    char dob_str[19] = {0};
                                    snprintf(dob_str, sizeof(dob_str), "%s %hhu, %hu", month_name_variations[1][employee[export_set[k] - lower_limit].birthdate.month - 1], employee[export_set[k] - lower_limit].birthdate.day, employee[export_set[k] - lower_limit].birthdate.year);
                                    fprintf(out_file, "| %-*d | %-*s | %*s | %*s | %*d | %-*s | %*s | %*s |\n", 
                                            index_len, export_set[k], 
                                            ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[0]), employee[export_set[k] - lower_limit].name, 
                                            ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[1]), employee[export_set[k] - lower_limit].phone_no, 
                                            ((exp_flags & MAX_WIDTH)? 18 : column_length[2]), dob_str,
                                            column_length[3], get_age(employee[export_set[k] - lower_limit].birthdate),
                                            column_length[4], ((employee[export_set[k] - lower_limit].gender == 'm') ? "Male" : "Female"), 
                                            ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[5]), employee[export_set[k] - lower_limit].qualification, 
                                            ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[6]), employee[export_set[k] - lower_limit].job_role);
                                }
                                fprintf(out_file, "+-%.*s---%.*s---%.*s---%.*s---%.*s---%.*s---%.*s---%.*s-+\n",
                                        index_len, sep_fill,
                                        ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[0]), sep_fill,
                                        ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[1]), sep_fill,
                                        ((exp_flags & MAX_WIDTH)? 18 : column_length[2]), sep_fill,
                                        column_length[3], sep_fill,
                                        column_length[4], sep_fill,
                                        ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[5]), sep_fill,
                                        ((exp_flags & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[6]), sep_fill);
                                fprintf(out_file, "[ Exported %d results | %d - %d | from %lld entries | from file: \"%s\" ]\n", records, export_set[0], export_set[records - 1] + 1, count, filename);
                            } else {
                                if (exp_flags & MAX_WIDTH) {
                                    fprintf(out_file, "#,NAME,PHONE NO.,DATE OF BIRTH,AGE,GENDER,QUALIFICATION,JOB ROLE\n");
                                } else {
                                    fprintf(out_file, "#,NAME,PHONE,DOB,AGE,GENDER,QUAL,JOB\n");
                                }
                                for (int k = 0; k < records; k++) {
                                    fprintf(out_file, "%d,", export_set[k]);
                                    print_csv_field(out_file, employee[export_set[k] - lower_limit].name);
                                    fputc(',', out_file);
                                    print_csv_field(out_file, employee[export_set[k] - lower_limit].phone_no);
                                    fputc(',', out_file);
                                    if (exp_flags & MAX_WIDTH) {
                                        char month[10];
                                        strcpy(month, month_name_variations[1][employee[export_set[k] - lower_limit].birthdate.month - 1]);
                                        month[0] = toupper((int)month[0]);
                                        fprintf(out_file, "\"%s %hhu, %04hu\",%d,", month, employee[export_set[k] - lower_limit].birthdate.day, employee[export_set[k] - lower_limit].birthdate.year, get_age(employee[export_set[k] - lower_limit].birthdate));
                                    } else {
                                        fprintf(out_file, "%02hhu-%02hhu-%04hu,%d,", employee[export_set[k] - lower_limit].birthdate.day, employee[export_set[k] - lower_limit].birthdate.month, employee[export_set[k] - lower_limit].birthdate.year, get_age(employee[export_set[k] - lower_limit].birthdate));
                                    }
                                    char gender_val[2] = {employee[export_set[k] - lower_limit].gender, '\0'};
                                    print_csv_field(out_file, !(exp_flags & MAX_WIDTH) ? gender_val : ((employee[export_set[k] - lower_limit].gender == 'm') ? "Male" : "Female"));
                                    fputc(',', out_file);
                                    print_csv_field(out_file, employee[export_set[k] - lower_limit].qualification);
                                    fputc(',', out_file);
                                    print_csv_field(out_file, employee[export_set[k] - lower_limit].job_role);
                                    fputc('\n', out_file);
                                }
                                fprintf(out_file, ",,,,,,,");
                            }
                            fclose(out_file);
                            fprintf(stdout, "\x1b[1;32mExported records to '%s' in current working directory.\x1b[0m\n", cmd_parsed[2]);
                            free(export_set);
                            export_set = NULL;
                            prompt = false;
                            break;
                        }
                        bool file_ok = true;
                        if (export_profile_data(filename, cmd_parsed[2], exp_flags, &file_ok, export_set, records) && file_ok) {
                            fprintf(stdout, "\x1b[1;32mExported records to '%s' in current working directory.\x1b[0m\n", cmd_parsed[2]);
                            prompt = false;
                        } else if (!file_ok) {
                            prompt = false;
                        } else {
                            fprintf(stderr, "\x1b[1;33mFailed to export records to '%s'.\x1b[0m\n", cmd_parsed[2]);
                            prompt = false;
                        }
                        free(export_set);
                        export_set = NULL;
                        break;
                    } else if (i < 16 /*save*/) {
                        if (arg_count > 3) {
                            fprintf(stderr, "\x1b[1;31mExceeding arguments for command: \"save / s\".\x1b[0m\n");
                            break;
                        }
                        if (arg_count == 3 && (strcmp(cmd_parsed[1], "-pswrd") == 0 || strcmp(cmd_parsed[1], "-password") == 0)) {
                            if (!is_valid_password(cmd_parsed[2])) {
                                break;
                            }
                            char *new_password = malloc(strlen(cmd_parsed[2]) + 1);
                            if (new_password == NULL || !register_string(new_password)) {
                                fprintf(stderr, "\x1b[1;31mUnknown Error! Failed to parse the new password. Password unchanged.\x1b[0m\n");
                                free(new_password);
                                mode |= MODE_ESC;
                                prompt = false;
                                break;
                            }
                            strcpy(new_password, cmd_parsed[2]);
                            release_string(password);
                            password = new_password;
                            for (int8_t i = 0; i < (int8_t)4; i++) {
                                password_hash[i] = 0;
                            }
                            change_password(password, password_hash);
                        } else if (arg_count == 2 && (strcmp(cmd_parsed[1], "-decrypted") == 0 || strcmp(cmd_parsed[1], "-decrypt") == 0 || strcmp(cmd_parsed[1], "-dcrpt") == 0)) {
                            release_string(password);
                            password = NULL;
                            for (int8_t i = 0; i < (int8_t)4; i++) {
                                password_hash[i] = 0;
                            }
                        } else {
                            fprintf(stderr, "\x1b[1;31mInvalid Arguments. Try using: { \"save -pswrd [password]\" or \"save -decrypted\" (to remove password protection) }.\x1b[0m\n");
                            break;
                        }
                        if (!save_database(filename, password, password_hash)) {
                            fprintf(stderr, "\x1b[1;31mFailed to save '%s'.\x1b[0m\n", filename);
                        }
                        break;
                    } else {
                        continue;
                    }
                }
            }
            free_string_array(cmd_parsed, arg_count);
        }
        if (mode & MODE_ESC) {
            if (!save_database(filename, password, password_hash)) {
                fprintf(stderr, "\x1b[1;31mFailed to save '%s'.\x1b[0m\n", filename);
                return 1;
            }
            break;
        }
        while (mode & MODE_S) {
            char *password_prompt;
            while ((password_prompt = get_string("\x1b[1;93mSave with%s? [\x1b[1;92mY\x1b[1;93m/\x1b[1;91mN\x1b[1;93m]:\x1b[0m ", (password == NULL)? "out password-protection" : " existing password")) == NULL || 
                (strcmp(password_prompt, "") != 0 && !to_lower_strcmp(password_prompt, "y") && !to_lower_strcmp(password_prompt, "yes") && !to_lower_strcmp(password_prompt, "n") && !to_lower_strcmp(password_prompt, "no"))) 
            {
                release_string(password_prompt);
                password_prompt = NULL;
            }
            bool chnge_pswrd = false;
            if (password_prompt[0] == 'N' || password_prompt[0] == 'n') {
                chnge_pswrd = true;
            }
            release_string(password_prompt);
            password_prompt = NULL; 
            if (chnge_pswrd) {
                bool valid_password = true;
                char *new_password = NULL;
                while ((new_password = get_password(&valid_password, "\x1b[1;34mEnter password for \"%s\": \x1b[0m", filename)) == NULL || !valid_password) {
                    if (new_password) {release_string(new_password); new_password = NULL;}
                }
                release_string(password);
                password = new_password;
                for (int8_t i = 0; i < (int8_t)4; i++) {
                    password_hash[i] = 0;
                }
                change_password(password, password_hash);
            }
            if (!save_database(filename, password, password_hash)) {
                fprintf(stderr, "\x1b[1;31mFailed to save '%s'. Please try again.\x1b[0m\n", filename);
            }
            mode &= ~MODE_S;
            prompt = true;
            break;
        }
        while (mode & MODE_F) {

            char *new_value;

            // Name
            while ((new_value = get_string("\x1b[2K\rFilter by name: ")) == NULL) {}
            if (new_value[0] == '\0' || strcmp(new_value, "All") == 0) {
                release_string(new_value);
                new_value = NULL;
            }
            release_string(filter.name);
            filter.name = new_value;

            // Phone number
            while ((new_value = get_string("\x1b[2K\rFilter by phone no: ")) == NULL) {}
            if (new_value[0] == '\0' || strcmp(new_value, "All") == 0) {
                release_string(new_value);
                new_value = NULL;
            }
            release_string(filter.phone_no);
            filter.phone_no = new_value;

            // Age
            long long age;

            do {
                age = get_int(10, "\x1b[2K\rFilter by age \x1b[2m(use '0' in place of 'All')\x1b[0m: ");
            } while (age < 0 || age > 150);
            if (age == 0) {
                printf("\b\x1b[1;33m(Warning! '0' is treated as qualifier: 'All' in context of age)\x1b[0m\n");
            }
            filter_age = (int)age;


            date_t new_filter = {0};
            // Date of Birth
            while ((new_value = get_string("\x1b[2K\rFilter by date of birth: ")) == NULL || (new_value[0] != '\0' && strcmp(new_value, "All") != 0 && !get_any_date(new_value, &new_filter, filtertag))) {
                if (new_value != NULL) {
                    fprintf(stderr, "\x1b[1;31mInvalid Date. Please enter a Valid Date or enter 'All'.\x1b[0m\n");
                    release_string(new_value);
                    new_value = NULL;
                }
            }
            release_string(new_value);
            new_value = NULL;
            filter.birthdate = new_filter;


            // Gender
            while ((new_value = get_string("\x1b[2K\rFilter by gender \x1b[2m(use 'male / m', 'female / f' or 'All')\x1b[0m: ")) == NULL || (new_value[0] != '\0' && strcmp(new_value, "All") != 0 && parse_gender(new_value) == 0)) {
                if (new_value != NULL) {
                    fprintf(stderr, "\x1b[1;31mInvalid gender. Use 'male / m', 'female / f' or 'All'.\x1b[0m\n");
                    release_string(new_value);
                    new_value = NULL;
                }
            }
            filter.gender = parse_gender(new_value);
            release_string(new_value);
            new_value = NULL;

            // Qualification
            while ((new_value = get_string("\x1b[2K\rFilter by qualification: ")) == NULL) {}
            if (new_value[0] == '\0' || strcmp(new_value, "All") == 0) {
                release_string(new_value);
                new_value = NULL;
            }
            release_string(filter.qualification);
            filter.qualification = new_value;

            // Job role
            while ((new_value = get_string("\x1b[2K\rFilter by job role: ")) == NULL) {}
            if (new_value[0] == '\0' || strcmp(new_value, "All") == 0) {
                release_string(new_value);
                new_value = NULL;
            }
            release_string(filter.job_role);
            filter.job_role = new_value;

            mode &= ~MODE_F;
            change_screen = true;
        }
        while (mode & MODE_A) {
            if ((count = get_profile_count(filename)) == MAX_PROFILE_RECORDS) {
                fprintf(stderr, "\x1b[1;33mUnable to append: maximum record count (%lld) reached for this file: '%s'.\x1b[0m\n", MAX_PROFILE_RECORDS, filename);
                mode &= ~MODE_A;
                break;
            } else if (count < 0) {
                mode &= ~MODE_A;
                break;
            }

            int append_attempts = 0;
            long long records = 0;
            char *new_value;
            long long append_limit = ((MAX_PROFILE_RECORDS - count) < 10)? (MAX_PROFILE_RECORDS - count) : 10;

            do {
                records = get_int(10, "\x1b[2K\rEnter the number of records you wish to append \x1b[2m(limit: %lld, 0 to exit)\x1b[0m: ", append_limit);
            } while (records > append_limit || records < 0);
            if (records == 0) {
                mode &= ~MODE_A;
                break;
            }

            for (int k = 0; k < (int)records; k++) {
                
                size_t fld_len = 0;

                // Name
                while ((new_value = get_string("\x1b[2K\rEnter name [%d]: ", k)) == NULL || new_value[0] == '\0' || strcmp(new_value, "All") == 0 || (fld_len = strlen(new_value)) > MAX_PROFILE_FIELD_LENGTH) {
                    if (fld_len > MAX_PROFILE_FIELD_LENGTH) {
                        fprintf(stderr, "\x1b[1;31mInput exceeds maximum length (%llu characters).\x1b[0m\n", MAX_PROFILE_FIELD_LENGTH);
                        fld_len = 0;
                    }
                    release_string(new_value);
                    new_value = NULL;
                }
                release_string(append.name);
                append.name = new_value;

                // Phone number
                while ((new_value = get_string("\x1b[2K\rEnter phone no [%d]: ", k)) == NULL || new_value[0] == '\0' || strcmp(new_value, "All") == 0 || (fld_len = strlen(new_value)) > MAX_PROFILE_FIELD_LENGTH) {
                    if (fld_len > MAX_PROFILE_FIELD_LENGTH) {
                        fprintf(stderr, "\x1b[1;31mInput exceeds maximum length (%llu characters).\x1b[0m\n", MAX_PROFILE_FIELD_LENGTH);
                        fld_len = 0;
                    }
                    release_string(new_value);
                    new_value = NULL;
                }
                release_string(append.phone_no);
                append.phone_no = new_value;

                // Date of birth
                date_t parsed_dob = {0};
                int dob_age = 0;
                while ((new_value = get_string("\x1b[2K\rEnter date of birth [%d] \x1b[2m(DD-MM-YYYY, age 16-150)\x1b[0m: ", k)) == NULL || !get_any_date(new_value, &parsed_dob, modiftag) || (dob_age = get_age(parsed_dob)) < 16 || dob_age > 150) {
                    if (new_value != NULL) {
                        fprintf(stderr, "\x1b[1;31mInvalid date of birth. Use a valid date (resulting age should be in range: 16-150).\x1b[0m\n");
                        release_string(new_value);
                        new_value = NULL;
                    }
                }
                release_string(new_value);
                new_value = NULL;
                append.birthdate = parsed_dob;

                // Gender
                while ((new_value = get_string("\x1b[2K\rEnter gender [%d] \x1b[2m(valid: 'male / m' or 'female / f')\x1b[0m: ", k)) == NULL || (append.gender = parse_gender(new_value)) == 0) {
                    if (new_value != NULL) {
                        fprintf(stderr, "\x1b[1;31mInvalid gender. Use 'male', 'female', 'm' or 'f'.\x1b[0m\n");
                        release_string(new_value);
                        new_value = NULL;
                    }
                }
                release_string(new_value);
                new_value = NULL;

                // Qualification
                while ((new_value = get_string("\x1b[2K\rEnter qualification [%d]: ", k)) == NULL || new_value[0] == '\0' || strcmp(new_value, "All") == 0 || (fld_len = strlen(new_value)) > MAX_PROFILE_FIELD_LENGTH) {
                    if (fld_len > MAX_PROFILE_FIELD_LENGTH) {
                        fprintf(stderr, "\x1b[1;31mInput exceeds maximum length (%llu characters).\x1b[0m\n", MAX_PROFILE_FIELD_LENGTH);
                        fld_len = 0;
                    }
                    release_string(new_value);
                    new_value = NULL;
                }
                release_string(append.qualification);
                append.qualification = new_value;

                // Job role
                while ((new_value = get_string("\x1b[2K\rEnter job role [%d]: ", k)) == NULL || new_value[0] == '\0' || strcmp(new_value, "All") == 0 || (fld_len = strlen(new_value)) > MAX_PROFILE_FIELD_LENGTH) {
                    if (fld_len > MAX_PROFILE_FIELD_LENGTH) {
                        fprintf(stderr, "\x1b[1;31mInput exceeds maximum length (%llu characters).\x1b[0m\n", MAX_PROFILE_FIELD_LENGTH);
                        fld_len = 0;
                    }
                    release_string(new_value);
                    new_value = NULL;
                }
                release_string(append.job_role);
                append.job_role = new_value;

                if (append.name != NULL && append.phone_no != NULL && append.qualification != NULL && append.job_role != NULL && (append.birthdate.day != 0 || append.birthdate.month != 0 || append.birthdate.year != 0) && append.gender != 0) {
                    int record_no = 0;
                    bool record_read = true;
                    bool record_match = exists_profile_data(append, filename, &record_read, &record_no, -1);
                    if (record_no == -1 || record_no == -2 || (!record_read && record_no < 0)) {
                        if (record_no == -1 || record_no == -2) {
                            count = record_no;
                        } else {
                            fprintf(stderr, "\x1b[1;31mFailed to check if Append Request [%d] matches any records in file: '%s'. File potentially corrupted\x1b[0m\n", k, filename); 
                        }
                        release_string(append.name);          append.name = NULL;
                        release_string(append.phone_no);      append.phone_no = NULL;
                        release_string(append.qualification); append.qualification = NULL;
                        release_string(append.job_role);      append.job_role = NULL;
                        append.birthdate = (date_t){0};
                        append.gender = 0;
                        mode &= ~MODE_A;
                        break;
                    }
                    if (record_match) {
                        fprintf(stderr, "\x1b[1;31mCannot append - Request [%d] matches existing record: Record #%d in this file: '%s'.\x1b[0m\n", k, record_no, filename);
                    } else if (append_profile_data(&append, 1)) {
                        release_profile_data(&employee, upper_limit - lower_limit);
                        count++;
                        upper_limit = (int)count;
                        if (upper_limit - lower_limit > default_lim) {
                            lower_limit = upper_limit - default_lim;
                        }
                        employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);
                    } else {
                        append_attempts++;
                        fprintf(stderr, "\x1b[1;31mFailed to append data to the file: '%s' (attempt %d).\x1b[0m\n", filename, append_attempts);
                        if ((count = get_profile_count(filename)) < 0) {
                            mode &= ~MODE_A;
                            break;
                        }
                        if (append_attempts < 3) {
                            k--;
                        } else {
                            append_attempts = 0;
                        }
                    }
                }
            }
            release_string(append.name);          append.name = NULL;
            release_string(append.phone_no);      append.phone_no = NULL;
            release_string(append.qualification); append.qualification = NULL;
            release_string(append.job_role);      append.job_role = NULL;
            append.birthdate = (date_t){0};
            append.gender = 0;
            mode &= ~MODE_A;
            change_screen = true;
        }
        while (mode & MODE_U) {
            long long prev_u = (long long)upper_limit;
            long long prev_l = (long long)lower_limit;
            fprintf(stderr, "\x1b[1;33mWarning! For current file: '%s' upper and lower limits must be in range: (%d, %d).\x1b[0m\n", filename, 0, (int)count);
            char *keep_curr = NULL;
            while ((keep_curr = get_string("\x1b[1;93mKeep current limits (%d, %d)? [\x1b[1;92mY\x1b[1;93m/\x1b[1;91mN\x1b[1;93m]:\x1b[0m ", lower_limit, upper_limit)) == NULL || 
                   (strcmp(keep_curr, "") != 0 && !to_lower_strcmp(keep_curr, "y") && !to_lower_strcmp(keep_curr, "yes") && !to_lower_strcmp(keep_curr, "n") && !to_lower_strcmp(keep_curr, "no"))) 
            {
                release_string(keep_curr);
                keep_curr = NULL;
            }
            bool change_loop = false;
            if (keep_curr[0] == 'N' || keep_curr[0] == 'n') {
                change_loop = true;
            }
            release_string(keep_curr);
            keep_curr = NULL; 
            if (!change_loop) {
                mode &= ~MODE_U;
                change_screen = false;
                prompt = true;
                break;
            }
            do {
                long long max_l = upper_limit;
                long long min_l = (max_l > MEMORY_LOAD_LIMIT) ? max_l - MEMORY_LOAD_LIMIT : 0LL;
                while ((prev_l = get_int(10, "Give lower limit in range (%lld, %lld): ", min_l, max_l)) == LLONG_MAX) {}

                long long min_u = prev_l;
                if (min_u < 0LL) {
                    min_u = 0LL;
                } else if (min_u > count) {
                    min_u = count;
                }
                long long max_u = (min_u + MEMORY_LOAD_LIMIT < count) ? min_u + MEMORY_LOAD_LIMIT : count;
                while ((prev_u = get_int(10, "Give upper limit in range (%lld, %lld): ", min_u, max_u)) == LLONG_MAX) {}
            } while (!(prev_u <= count && prev_u >= prev_l && prev_l >= 0 && prev_u - prev_l <= MEMORY_LOAD_LIMIT));
            release_profile_data(&employee, upper_limit - lower_limit);
            upper_limit = (int)prev_u;
            lower_limit = (int)prev_l;
            employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);
            mode &= ~MODE_U;
            change_screen = true;
        }
        while (mode & MODE_D) {
            char *keep_curr = NULL;
            int records = 0;
            long long rec = 0;
            count = get_profile_count(filename);
            if (count == 0) {
                fprintf(stderr, "\x1b[1;33mFile has no records. Not possible to delete records on an empty file.\x1b[0m\n");
                mode &= ~MODE_D;
                prompt = true;
                break;   
            } else if (count < 0) {
                mode &= ~MODE_D;
                break;
            }
            long long lim = (count < 10)? count : 10;
            do {
                rec = get_int(10, "\x1b[2K\rEnter the number of records you wish to delete \x1b[2m(limit: %lld, 0 to exit)\x1b[0m: ", lim);
            } while (rec > lim || rec < 0);
            records = (int)rec;
            if (records == 0) {
                mode &= ~MODE_D;
                prompt = true;
                break;
            }
            fprintf(stdout, "\x1b[1;93mWarning! Deletion of records will be permanent.\n");
            while ((keep_curr = get_string("Are you sure you want to delete %d record(s) permanently? \x1b[2m(This action is irreversible)\x1b[0m [\x1b[1;92mY\x1b[1;93m/\x1b[1;91mN\x1b[1;93m]:\x1b[0m ", records)) == NULL || 
                   (strcmp(keep_curr, "") != 0 && !to_lower_strcmp(keep_curr, "y") && !to_lower_strcmp(keep_curr, "yes") && !to_lower_strcmp(keep_curr, "n") && !to_lower_strcmp(keep_curr, "no")))
            {
                release_string(keep_curr);
                keep_curr = NULL;
            }
            bool delete_entries = true;
            if (keep_curr[0] == 'N' || keep_curr[0] == 'n') {
                delete_entries = false;
            }
            release_string(keep_curr);
            keep_curr = NULL;
            if (!delete_entries) {
                mode &= ~MODE_D;
                prompt = true;
                break;
            }
            int *deletion_set = malloc(records*sizeof(int));
            if (deletion_set == NULL) {
                fprintf(stderr, "\x1b[1;31mMemory allocation for records failed. Please try again.\x1b[0m\n");
                continue;
            }
            for (int i = 0; i < records; i++) {
                deletion_set[i] = INT_MAX;
            }
            int min = -1;
            for (int k = 0; k < records; k++) {
                if ((records - k) == (count - 1 - min)) {
                    for (int q = 0; q < records - k; q++) {
                        deletion_set[k + q] = min + 1 + q;
                    }
                    break;
                }
                long long tmp = 0;
                long long max_index = count - (long long)records + (long long)k;
                do {
                    tmp = get_int(10, "Enter the deletion record [%d] \x1b[2m(in range from \x1b[0m'%d'\x1b[2m to \x1b[0m'%lld'\x1b[2m)\x1b[0m: ", k, min+1, max_index);
                    if (tmp == LLONG_MAX) {
						continue;
					} else if (tmp > max_index) {
                        fprintf(stderr, "\x1b[1;31mDeletion Record [%d] - Index Error: Record #%lld exceeds the largest available index for this selection: Record #%lld.\x1b[0m\n", k, tmp, max_index);
                    } else if (tmp <= min && min != -1) {
                        fprintf(stderr, "\x1b[1;31mDeletion Record [%d] - Index Error: Record #%lld cannot precede Record #%d in ascending order entry.\x1b[0m\n", k, tmp, min);
                    } else if (tmp < 0) {
                        fprintf(stderr, "\x1b[1;31mDeletion Record [%d] - Index Error: The smallest possible record index is 0.\x1b[0m\n", k);
                    }
                } while (tmp > max_index || tmp <= min);
                deletion_set[k] = (int)tmp;
                min = (int)tmp;
            }
            fprintf(stdout, "\x1b[1;33mWARNING! The command will delete the following records:");
            for (int k = 0; k < records; k++) {
                if (k == records - 1 && records > 1) {
                    fprintf(stdout, " and");
                } else if (k > 0) {
                    fprintf(stdout, ",");
                }
                fprintf(stdout, " Record #%d", deletion_set[k]);
            }
            fprintf(stdout, ".\x1b[0m\n");
            while ((keep_curr = get_string("Do you wish to continue? \x1b[2m(This action is irreversible)\x1b[0m [\x1b[1;92mY\x1b[1;93m/\x1b[1;91mN\x1b[1;93m]:\x1b[0m ", records)) == NULL || 
                   (strcmp(keep_curr, "") != 0 && !to_lower_strcmp(keep_curr, "y") && !to_lower_strcmp(keep_curr, "yes") && !to_lower_strcmp(keep_curr, "n") && !to_lower_strcmp(keep_curr, "no")))
            {
                release_string(keep_curr);
                keep_curr = NULL;
            }
            bool cont_del = false;
            if (keep_curr[0] == 'Y' || keep_curr[0] == 'y') {
                cont_del = true;
            }
            release_string(keep_curr);
            keep_curr = NULL;
            if (!cont_del) {
                free(deletion_set);
                deletion_set = NULL;
                continue;
            }
            release_profile_data(&employee, upper_limit - lower_limit);
            size_t new_count = (size_t)count - (size_t)records; 
            bool file_ok = true;
            if (delete_profile_data(filename, &file_ok, deletion_set, records) && file_ok) {
                count = (long long)new_count;
                while ((records--) > 0) {
                    if (lower_limit > 0 && upper_limit > 0) { 
                        lower_limit--;
                        upper_limit--;
                    }
                }
                if (upper_limit > (int)new_count) {
                    upper_limit = (int)new_count;
                }
                if (lower_limit > upper_limit) {
                    lower_limit = upper_limit;
                }
                change_screen = true;
                mode &= ~MODE_D;
                prompt = false;
            } else if (!file_ok) {
                mode &= ~MODE_D;
                prompt = false;
            } else {
                mode &= ~MODE_D;
                prompt = true; 
            }
            free(deletion_set);
            deletion_set = NULL;
            employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);
            break;
        }
        while (mode & MODE_O) {
            if ((count = get_profile_count(filename)) == 0) {
                fprintf(stderr, "\x1b[1;33mFile has no records. Not possible to overwrite records on an empty file.\x1b[0m\n");
                mode &= ~MODE_O;
                prompt = true;
                break;
            } else if (count < 0) {
                mode &= ~MODE_O;
                break;
            }
            if (dynamic_overwrite == -1) {
                long long over_tmp = LLONG_MAX;
                do {
                    over_tmp = get_int(10, "Enter the record index for '%s' you want to edit \x1b[2m(valid range - (0, %lld))\x1b[0m: ", filename, count - 1);
                    if (over_tmp == LLONG_MAX) {
						continue;
					} else if (over_tmp < 0 || over_tmp >= count) {
                        fprintf(stderr, "\x1b[1;31mRecord #%lld is not in valid range (0, %lld) for the file '%s'.\x1b[0m\n", over_tmp, count - 1, filename);
                    }
                } while (over_tmp < 0 || over_tmp >= count);
                dynamic_overwrite = (int)over_tmp;
            }
            profile modify = {NULL, NULL, NULL, NULL, {0}, 0};
            profile *existing = retrieve_profile_data(filename, dynamic_overwrite, dynamic_overwrite + 1);

            char *tmp = NULL;
            while ((tmp = get_string("Modify name [Record #%d: %s] \x1b[2m(or Press Enter to skip)\x1b[0m: ", dynamic_overwrite, existing[0].name)) == NULL || (tmp[0] != '\0' && strlen(tmp) > MAX_PROFILE_FIELD_LENGTH)) {
                if (tmp != NULL) {
                    fprintf(stderr, "\x1b[1;31mCannot modify! Field exceeds maximum length (%llu characters).\x1b[0m\n", MAX_PROFILE_FIELD_LENGTH);
                    release_string(tmp);
                    tmp = NULL;
                }
            }
            if (tmp[0] == '\0' || strcmp(tmp, "All") == 0) {
                release_string(tmp);
                tmp = NULL;
            }
            modify.name = tmp;
            tmp = NULL;

            while ((tmp = get_string("Modify phone no. [Record #%d: %s] \x1b[2m(or Press Enter to skip)\x1b[0m: ", dynamic_overwrite, existing[0].phone_no)) == NULL || (tmp[0] != '\0' && strlen(tmp) > MAX_PROFILE_FIELD_LENGTH)) {
                if (tmp != NULL) {
                    fprintf(stderr, "\x1b[1;31mCannot modify! Field exceeds maximum length (%llu characters).\x1b[0m\n", MAX_PROFILE_FIELD_LENGTH);
                    release_string(tmp);
                    tmp = NULL;
                }
            }
            if (tmp[0] == '\0' || strcmp(tmp, "All") == 0) {
                release_string(tmp);
                tmp = NULL;
            }
            modify.phone_no = tmp;
            tmp = NULL;

            date_t parsed_dob = {0};
            int dob_age = 0;
            char buffer[10];
            strcpy(buffer, month_name_variations[1][existing[0].birthdate.month - 1]);
            buffer[0] = toupper(buffer[0]);
            while ((tmp = get_string("Modify date of birth [Record #%d: %s %hhu, %hu] \x1b[2m(or Press Enter to skip)\x1b[0m: ", dynamic_overwrite, buffer, existing[0].birthdate.day, existing[0].birthdate.year)) == NULL || (tmp[0] != '\0' && (!get_any_date(tmp, &parsed_dob, modiftag) || (dob_age = get_age(parsed_dob)) < 16 || dob_age > 150))) {
                if (tmp != NULL) {
                    fprintf(stderr, "\x1b[1;31mInvalid date of birth: \"%s\".\x1b[1;33m Enter valid date of birth. Resulting age should be in range (16, 150) for successful modification.\x1b[0m\n", tmp);
                    release_string(tmp);
                    tmp = NULL;
                }
                parsed_dob = (date_t){0};
            }
            modify.birthdate = parsed_dob;
            release_string(tmp);
            tmp = NULL;

            while ((tmp = get_string("Modify gender [Record #%d: %s] \x1b[2m(or Press Enter to skip)\x1b[0m: ", dynamic_overwrite, ((existing[0].gender == 'm') ? "Male" : "Female"))) == NULL || (tmp[0] != '\0' && strcmp(tmp, "All") != 0 && parse_gender(tmp) == 0)) {
                if (tmp != NULL) {
                    fprintf(stderr, "\x1b[1;31mInvalid gender. Use 'male', 'female', 'm', 'f' or 'All'.\x1b[0m\n");
                    release_string(tmp);
                    tmp = NULL;
                }
            }
            modify.gender = parse_gender(tmp);
            release_string(tmp);
            tmp = NULL;

            while ((tmp = get_string("Modify qualification [Record #%d: %s] \x1b[2m(or Press Enter to skip)\x1b[0m: ", dynamic_overwrite, existing[0].qualification)) == NULL || (tmp[0] != '\0' && strlen(tmp) > MAX_PROFILE_FIELD_LENGTH)) {
                if (tmp != NULL) {
                    fprintf(stderr, "\x1b[1;31mCannot modify! Field exceeds maximum length (%llu characters).\x1b[0m\n", MAX_PROFILE_FIELD_LENGTH);
                    release_string(tmp);
                    tmp = NULL;
                }
            }
            if (tmp[0] == '\0' || strcmp(tmp, "All") == 0) {
                release_string(tmp);
                tmp = NULL;
            }
            modify.qualification = tmp;
            tmp = NULL;
            while ((tmp = get_string("Modify job role [Record #%d: %s] \x1b[2m(or Press Enter to skip)\x1b[0m: ", dynamic_overwrite, existing[0].job_role)) == NULL || (tmp[0] != '\0' && strlen(tmp) > MAX_PROFILE_FIELD_LENGTH)) {
                if (tmp != NULL) {
                    fprintf(stderr, "\x1b[1;31mCannot modify! Field exceeds maximum length (%llu characters).\x1b[0m\n", MAX_PROFILE_FIELD_LENGTH);
                    release_string(tmp);
                    tmp = NULL;
                }
            }
            if (tmp[0] == '\0' || strcmp(tmp, "All") == 0) {
                release_string(tmp);
                tmp = NULL;
            }
            modify.job_role = tmp;
            tmp = NULL;

            profile to_test = existing[0];
            if (modify.name != NULL)            {to_test.name = modify.name;}
            if (modify.phone_no != NULL)        {to_test.phone_no = modify.phone_no;}
            if (modify.qualification != NULL)   {to_test.qualification = modify.qualification;}
            if (modify.job_role != NULL)        {to_test.job_role = modify.job_role;}
            if (modify.birthdate.day != 0 || modify.birthdate.month != 0 || modify.birthdate.year != 0) 
            {
                to_test.birthdate = modify.birthdate;
            }
            if (modify.gender != 0)             {to_test.gender = modify.gender;}

            int record_no = 0;
            bool record_read = true;
            bool record_match = exists_profile_data(to_test, filename, &record_read, &record_no, dynamic_overwrite);
            release_profile_data(&existing, 1);
            if (record_no == -1 || record_no == -2 || (!record_read && record_no < 0)) {
                if (record_no == -1 || record_no == -2) {
                    count = record_no;
                } else {
                    fprintf(stderr, "\x1b[1;31mFailed to check if overwrite request matches any records in file: '%s'. File potentially corrupted\x1b[0m\n", filename); 
                }
                release_string(modify.name);          modify.name = NULL;
                release_string(modify.phone_no);      modify.phone_no = NULL;
                release_string(modify.qualification); modify.qualification = NULL;
                release_string(modify.job_role);      modify.job_role = NULL;
                modify.birthdate = (date_t){0};
                mode &= ~MODE_O;
                break;
            }
            if (record_match) {
                fprintf(stderr, "\x1b[1;31mCannot modify - request matches existing record: Record #%d in this file: '%s'.\x1b[0m\n", record_no, filename);
                release_string(modify.name);          modify.name = NULL;
                release_string(modify.phone_no);      modify.phone_no = NULL;
                release_string(modify.qualification); modify.qualification = NULL;
                release_string(modify.job_role);      modify.job_role = NULL;
                modify.birthdate = (date_t){0}; 
                continue;
            } 
            bool file_ok = true;
            release_profile_data(&employee, upper_limit - lower_limit);                   
            if (overwrite_profile_data(filename, &file_ok, dynamic_overwrite, &modify) && file_ok) {
                change_screen = true;
                mode &= ~MODE_O;
            } else if (!file_ok) {
                change_screen = false;
                mode &= ~MODE_O;                
            }
            release_string(modify.name); 
            modify.name = NULL; 
            release_string(modify.phone_no); 
            modify.phone_no = NULL; 
            release_string(modify.qualification); 
            modify.qualification = NULL; 
            release_string(modify.job_role); 
            modify.job_role = NULL; 
            modify.birthdate = (date_t){0}; 
            employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);
        }
        while (mode & MODE_E) {
            int records = 0;
            long long rec = 0;
            count = get_profile_count(filename);
            if (count == 0) {
                fprintf(stderr, "\x1b[1;33mFile has no records. Not possible to export records on an empty file.\x1b[0m\n");
                mode &= ~MODE_E;
                prompt = true;
                break;   
            } else if (count < 0) {
                mode &= ~MODE_E;
                break;
            }
            long long lim = (count < 10)? count : 10;
            do {
                rec = get_int(10, "\x1b[2K\rEnter the number of records you wish to export \x1b[2m(limit: %lld, 0 to exit)\x1b[0m: ", lim);
            } while (rec > lim || rec < 0);
            records = (int)rec;
            if (records == 0) {
                mode &= ~MODE_E;
                prompt = true;
                break;
            }
            int *export_set = malloc(records*sizeof(int));
            if (export_set == NULL) {
                fprintf(stderr, "\x1b[1;31mMemory allocation for records failed. Please try again.\x1b[0m\n");
                continue;
            }
            for (int i = 0; i < records; i++) {
                export_set[i] = INT_MAX;
            }
            int min = -1;
            for (int k = 0; k < records; k++) {
                if ((records - k) == (count - 1 - min)) {
                    for (int q = 0; q < records - k; q++) {
                        export_set[k + q] = min + 1 + q;
                    }
                    break;
                }
                long long tmp = 0;
                long long max_index = count - (long long)records + (long long)k;
                do {
                    tmp = get_int(10, "Enter the Record to Export [%d] \x1b[2m(in range from \x1b[0m'%d'\x1b[2m to \x1b[0m'%lld'\x1b[2m)\x1b[0m: ", k, min+1, max_index);
                    if (tmp == LLONG_MAX) {
						continue;
					} else if (tmp > max_index) {
                        fprintf(stderr, "\x1b[1;31mRecord [%d] - Index Error: Record #%lld exceeds the largest available index for this selection: Record #%lld.\x1b[0m\n", k, tmp, max_index);
                    } else if (tmp <= min && min != -1) {
                        fprintf(stderr, "\x1b[1;31mRecord [%d] - Index Error: Record #%lld cannot precede Record #%d in ascending order entry.\x1b[0m\n", k, tmp, min);
                    } else if (tmp < 0) {
                        fprintf(stderr, "\x1b[1;31mRecord [%d] - Index Error: The smallest possible record index is 0.\x1b[0m\n", k);
                    }
                } while (tmp > max_index || tmp <= min);
                export_set[k] = (int)tmp;
                min = (int)tmp;
            }
            fprintf(stdout, "\x1b[1;33mYou have selected the following records:");
            for (int k = 0; k < records; k++) {
                if (k == records - 1 && records > 1) {
                    fprintf(stdout, " and");
                } else if (k > 0) {
                    fprintf(stdout, ",");
                }
                fprintf(stdout, " Record #%d", export_set[k]);
            }
            fprintf(stdout, "\x1b[0m\n");
            char *format;
            unsigned char exit0_csv_1_txt_2 = 0xff;
            while (exit0_csv_1_txt_2 == 0xff) {
                format = get_string("Export as plain text or CSV? \x1b[2m(options: \"csv\", \"txt\" or \"csv | max_width\" or \"txt | max_width\" Press ENTER to exit)\x1b[0m: ");
                if (format == NULL)     {continue;}
                if (to_lower_strcmp(format, "")) {
                    exit0_csv_1_txt_2 = 0;
                } 
                if (to_lower_strcmp(format, "txt") || to_lower_strcmp(format, "text") || to_lower_strcmp(format, "plain text")) {
                    exit0_csv_1_txt_2 = 0b10;
                } 
                if (to_lower_strcmp(format, "csv") || to_lower_strcmp(format, "comma seperated values")) {
                    exit0_csv_1_txt_2 = 0b1;
                } 
                if (to_lower_strcmp(format, "txt | max_width")) {
                    exit0_csv_1_txt_2 = 0b10;
                    exit0_csv_1_txt_2 |= 0b100;
                } 
                if (to_lower_strcmp(format, "csv | max_width")) {
                    exit0_csv_1_txt_2 = 0b1;
                    exit0_csv_1_txt_2 |= 0b100;
                }
                release_string(format);
                format = NULL;
            }
            if (exit0_csv_1_txt_2 == 0) {
                mode &= ~MODE_E;
                prompt = true;
                free(export_set);
                export_set = NULL;
                break;
            }
            char *out_fn = NULL;
            const char *extension = ((exit0_csv_1_txt_2 & TXT) ? ".txt" : ".csv");
            do {
                out_fn = get_string("Enter filename \x1b[2m(.%s will be added automatically%s)\x1b[0m: ", (exit0_csv_1_txt_2 & TXT)? "txt" : "csv" , (exit0_csv_1_txt_2 & MAX_WIDTH)? " | max-width applied" : "");
                if (out_fn != NULL) {
                    size_t len = strlen(out_fn);
                    char *fn_tmp = malloc(len + 5);
                    if (fn_tmp == NULL) {
                        release_string(out_fn);
                        out_fn = NULL;
                        continue;
                    }
                    memcpy(fn_tmp, out_fn, len);
                    memcpy(fn_tmp + len, extension, 5);
                    if (!register_string(fn_tmp)) {
                        free(fn_tmp);
                        release_string(out_fn);
                        out_fn = NULL;
                        continue;
                    }
                    release_string(out_fn);
                    out_fn = fn_tmp;
                }
            } while (out_fn == NULL);
            if (export_set[0] >= lower_limit && export_set[records - 1] < upper_limit) {
                FILE *out_file = fopen(out_fn, "w");
                if (out_file == NULL) {
                    fprintf(stderr, "\x1b[1;31mFailed to create Export File: '%s'. ", out_fn);
                    perror("File Error:");
                    fprintf(stderr, "\x1b[0m");
                    release_string(out_fn);
                    mode &= ~MODE_E;
                    prompt = true;
                    free(export_set);
                    export_set = NULL;
                    break;           
                }
                int index_len = ((upper_limit > 0)? digit_len(upper_limit - 1, 10) : 1);
                if (exit0_csv_1_txt_2 & TXT) {
                    fprintf(out_file, "+-%.*s---%.*s---%.*s---%.*s---%.*s---%.*s---%.*s---%.*s-+\n",
                            index_len, sep_fill,
                            ((exit0_csv_1_txt_2 & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[0]), sep_fill,
                            ((exit0_csv_1_txt_2 & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[1]), sep_fill,
                            ((exit0_csv_1_txt_2 & MAX_WIDTH)? 18 : column_length[2]), sep_fill,
                            column_length[3], sep_fill,
                            column_length[4], sep_fill,
                            ((exit0_csv_1_txt_2 & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[5]), sep_fill,
                            ((exit0_csv_1_txt_2 & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[6]), sep_fill);
                    fprintf(out_file, "| %-*s | %-*s | %*s | %*s | %-*s | %*s | %*s | %*s |\n", index_len, "#",
                            ((exit0_csv_1_txt_2 & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[0]), "NAME",
                            ((exit0_csv_1_txt_2 & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[1]), "PHONE NO.",
                            ((exit0_csv_1_txt_2 & MAX_WIDTH)? 18 : column_length[2]), "DATE OF BIRTH",
                            column_length[3], "AGE",
                            column_length[4], "GENDER",
                            ((exit0_csv_1_txt_2 & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[5]), "QUALIFICATION",
                            ((exit0_csv_1_txt_2 & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[6]), "JOB TITLE");
                    for (int k = 0; k < records; k++) {
                        char dob_str[19] = {0};
                        char employee_month[10] = {0};
                        strcpy(employee_month, month_name_variations[1][employee[export_set[k] - lower_limit].birthdate.month - 1]);
                        employee_month[0] = toupper((int)employee_month[0]);
                        snprintf(dob_str, sizeof(dob_str), "%s %hhu, %hu", employee_month, employee[export_set[k] - lower_limit].birthdate.day, employee[export_set[k] - lower_limit].birthdate.year);
                        fprintf(out_file, "| %-*d | %-*s | %*s | %*s | %*d | %-*s | %*s | %*s |\n",
                                index_len, export_set[k],
                                ((exit0_csv_1_txt_2 & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[0]), employee[export_set[k] - lower_limit].name,
                                ((exit0_csv_1_txt_2 & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[1]), employee[export_set[k] - lower_limit].phone_no,
                                ((exit0_csv_1_txt_2 & MAX_WIDTH)? 18 : column_length[2]), dob_str,
                                column_length[3], get_age(employee[export_set[k] - lower_limit].birthdate),
                                column_length[4], ((employee[export_set[k] - lower_limit].gender == 'm') ? "Male" : "Female"),
                                ((exit0_csv_1_txt_2 & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[5]), employee[export_set[k] - lower_limit].qualification,
                                ((exit0_csv_1_txt_2 & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[6]), employee[export_set[k] - lower_limit].job_role);
                    }
                    fprintf(out_file, "+-%.*s---%.*s---%.*s---%.*s---%.*s---%.*s---%.*s---%.*s-+\n",
                            index_len, sep_fill,
                            ((exit0_csv_1_txt_2 & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[0]), sep_fill,
                            ((exit0_csv_1_txt_2 & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[1]), sep_fill,
                            ((exit0_csv_1_txt_2 & MAX_WIDTH)? 18 : column_length[2]), sep_fill,
                            column_length[3], sep_fill,
                            column_length[4], sep_fill,
                            ((exit0_csv_1_txt_2 & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[5]), sep_fill,
                            ((exit0_csv_1_txt_2 & MAX_WIDTH)? (int)MAX_PROFILE_FIELD_LENGTH : column_length[6]), sep_fill);
                    fprintf(out_file, "[ Exported %d results | %d - %d | from %lld entries | from file: \"%s\" ]\n", records, export_set[0], export_set[records - 1] + 1, count, filename);
                    fprintf(stdout, "\x1b[1;32mExported records to '%s' in current working directory.\x1b[0m\n", out_fn);
                } else {
                    if (exit0_csv_1_txt_2 & MAX_WIDTH) {
                        fprintf(out_file, "#,NAME,PHONE NO.,DATE OF BIRTH,AGE,GENDER,QUALIFICATION,JOB ROLE\n");
                    } else {
                        fprintf(out_file, "#,NAME,PHONE,DOB,AGE,GENDER,QUAL,JOB\n");
                    }
                    for (int k = 0; k < records; k++) {
                        fprintf(out_file, "%d,", export_set[k]);

                        print_csv_field(out_file, employee[export_set[k] - lower_limit].name);
                        fputc(',', out_file);

                        print_csv_field(out_file, employee[export_set[k] - lower_limit].phone_no);
                        fputc(',', out_file);

                      if (exit0_csv_1_txt_2 & MAX_WIDTH) {
                          char month[10];
                          strcpy(month, month_name_variations[1][employee[export_set[k] - lower_limit].birthdate.month - 1]);
                          month[0] = toupper((int)month[0]);
                          fprintf(out_file, "\"%s %hhu, %04hu\",%d,", month,
                                  employee[export_set[k] - lower_limit].birthdate.day,
                                  employee[export_set[k] - lower_limit].birthdate.year,
                                  get_age(employee[export_set[k] - lower_limit].birthdate));
                      } else {
                          fprintf(out_file, "%02hhu-%02hhu-%04hu,%d,",
                                  employee[export_set[k] - lower_limit].birthdate.day,
                                  employee[export_set[k] - lower_limit].birthdate.month,
                                  employee[export_set[k] - lower_limit].birthdate.year,
                                  get_age(employee[export_set[k] - lower_limit].birthdate));
                      }

                        char gender_val[2] = {employee[export_set[k] - lower_limit].gender, '\0'};
                        print_csv_field(out_file, !(exit0_csv_1_txt_2 & MAX_WIDTH) ? gender_val : ((employee[export_set[k] - lower_limit].gender == 'm') ? "Male" : "Female"));
                        fputc(',', out_file);

                        print_csv_field(out_file, employee[export_set[k] - lower_limit].qualification);
                        fputc(',', out_file);

                        print_csv_field(out_file, employee[export_set[k] - lower_limit].job_role);
                        fputc('\n', out_file);
                    }
                    fprintf(out_file, ",,,,,,,");
                    fprintf(stdout, "\x1b[1;32mExported records to '%s' in current working directory.\x1b[0m\n", out_fn);
                }
                fclose(out_file);
                release_string(out_fn);
                mode &= ~MODE_E;
                prompt = true;
                free(export_set);
                export_set = NULL;
                break;
            }
            release_profile_data(&employee, upper_limit - lower_limit);
            bool file_ok = true;
            if (export_profile_data(filename, out_fn, exit0_csv_1_txt_2, &file_ok, export_set, records) && file_ok) {
                fprintf(stdout, "\x1b[1;32mExported records to '%s' in current working directory.\x1b[0m\n", out_fn);
                mode &= ~MODE_E;
                prompt = true;
            } else if (!file_ok) {
                mode &= ~MODE_E;
                prompt = false;
            } else {
                fprintf(stderr, "\x1b[1;33mFailed to export records to '%s'.\x1b[0m\n", out_fn);
                mode &= ~MODE_E;
                prompt = true; 
            }
            free(export_set);
            release_string(out_fn);
            export_set = NULL;
            employee = retrieve_profile_data(filename, (size_t)lower_limit, (size_t)upper_limit);
            break;
        }
    }
    release_string(filter.name);
    release_string(filter.phone_no);
    release_string(filter.qualification);
    release_string(filter.job_role);
    release_string(append.name);
    release_string(append.phone_no);
    release_string(append.qualification);
    release_string(append.job_role);
    release_string(filename);
    return 0;
}
