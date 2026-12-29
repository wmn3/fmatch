#ifndef MATCH_H
#define MATCH_H
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "db.h"
#include "utils.h"

typedef struct {
    bool is_found;
    char *path;
    EntryType type;
} MatchResult;


void match(int argc, const char **argv);
#endif
