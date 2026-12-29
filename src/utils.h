#ifndef UTILS_H
#define UTILS_H

typedef enum {
    EntryFile,
    EntryDir,
    EntrySymlink,
    EntryNotPresent
} EntryType;

EntryType get_type(const char *path);
int rstrstr(const char *from, int offset, const char *substring);
char *expand_home(const char *path);
char *concat_strings(const char *first, const char *second);
char *read_file(const char *path);
void mkdirs(const char *path);
void overwrite_file(const char *path, const char *content);

#endif
