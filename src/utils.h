#ifndef UTILS_H
#define UTILS_H
#include <sys/stat.h>
#include <stdlib.h>
#include "db.h"

EntryType get_type(const char *path);
bool dir_exists(const char *path);
int rstrstr(const char *from, int offset, const char *substring);
bool contains(int argc, const char **argv, const char *string);
char *expand_home(const char *path);
char *concat_strings(const char *first, const char *second);
char *read_file(const char *path);

#endif
