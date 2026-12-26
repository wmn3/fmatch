#ifndef UTILS_H
#define UTILS_H
#include <sys/stat.h>
#include <stdlib.h>

bool dir_exists(const char *path);
int rstrstr(const char *from, int offset, const char *substring);

#endif
