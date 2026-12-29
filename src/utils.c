#include <sys/stat.h>
#include <assert.h>
#include <stdio.h>
#include <stdbool.h>
#include <pwd.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

#include "utils.h"


char *expand_home(const char *path) {
    if (path[0] != '~') {
        return strdup(path);
    }
    const char *home_dir = getenv("HOME");
    if (home_dir == NULL) {
        struct passwd *pw = getpwuid(getuid());
        if (pw != NULL) {
            home_dir = pw->pw_dir;
        }
    }
    char *expanded_path = malloc(strlen(path + 1) + strlen(home_dir) + 1);
    strcpy(expanded_path, home_dir);
    strcat(expanded_path, path + 1);
    return expanded_path;
}

EntryType get_type(const char *path) {
    struct stat info;
    if (stat(path, &info) != 0) {
        return EntryNotPresent;
    }
    if (S_ISDIR(info.st_mode)) {
        return EntryDir;
    } else if (S_ISREG(info.st_mode)) {
        return EntryFile;
    } else if (S_ISLNK(info.st_mode)) {
        return EntrySymlink;
    }
    return EntryNotPresent;
}

int rstrstr(const char *from, int offset, const char *substring) {
    int i = offset;
    while (i >= 0) {
        bool is_matching = true;
        size_t k = 0;
        while (substring[k]) {
            if (from[i + k] != substring[k]) {
                is_matching = false;
            }
            k++;
        }
        if (is_matching) {
            return i;
        }
        i--;
    }
    return -1;
}


char *concat_strings(const char *first, const char *second) {
    char *result = malloc(strlen(first) + strlen(second) + 1);
    result[0] = 0;
    strcpy(result, first);
    strcat(result, second);
    return result;
}
char *read_file(const char *path) {
    FILE *fptr = fopen(path, "r");
    if (fptr == NULL) {
        printf("echo 'fmatch::Error: could not load configuration'");
        fclose(fptr);
        return NULL;
    }
    if (fseek(fptr, 0, SEEK_END) != 0) {
        fclose(fptr);
        printf("echo 'fmatch::Error: could not load configuration'");
        return NULL;
    }
    long file_size = ftell(fptr);
    fseek(fptr, 0, SEEK_SET);
    char *content = malloc(file_size + 1);
    size_t bytes_read = fread(content, 1, file_size, fptr);
    content[bytes_read] = 0;
    fclose(fptr);
    return content;
}
void mkdirs(const char *path) {
    char *path_copy = strdup(path);
    size_t i = 0;
    size_t len = 0;
    while (path_copy[i]) {
        if (path_copy[i] != '/') {
            len++;
            i++;
        } else if (i == 0) {
            i++;
            size_t count = 0;
            while (path_copy[i]) {
                if (path_copy[i] == '/') {
                    if (count == 1) {
                        i++;
                        break;
                    }
                    count++;
                }
                i++;
            }
        } else {
            path_copy[i] = 0;
            EntryType type = get_type(path_copy);
            if (type == EntryNotPresent) {
                mkdir(path_copy, 0755);
            } else if (type != EntryDir) {
                printf("fmatch::MkdirsError");
                return;
            }
            path_copy[i] = '/';
            i++;
        }
    }
    mkdir(path_copy, 0755);
}
void overwrite_file(const char *path, const char *content) {
    FILE *fptr = fopen(path, "w");
    assert(fptr != NULL);
    assert(fputs(content, fptr) != EOF);
    fclose(fptr);
}
