#ifndef UTILS_H
#define UTILS_H
#include <sys/stat.h>
#include <stdlib.h>
#include "db.h"

EntryType get_type(const char *path);
bool dir_exists(const char *path);
int rstrstr(const char *from, int offset, const char *substring);

#endif
