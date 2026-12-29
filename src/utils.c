#ifndef UTILS_H
#define UTILS_H
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <stdbool.h>
#include "db.h"
#include <pwd.h>
#include <unistd.h>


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
    strcat(expanded_path, home_dir);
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


bool contains(int argc, const char **argv, int offset, const char *string) {
    for (size_t i = offset; i < argc; i++) {
        if (strcmp(argv[i], string) == 0) {
            return true;
        }
    }
    return false;
}
char *concat_strings(const char *first, const char *second) {
    char *result = malloc(strlen(first) + strlen(second) + 1);
    strcat(result, first);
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

#endif
