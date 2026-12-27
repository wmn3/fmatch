#ifndef UTILS_H
#define UTILS_H
#include <sys/stat.h>
#include <stdlib.h>
#include <stdbool.h>
#include "db.h"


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

#endif
