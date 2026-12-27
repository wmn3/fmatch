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
} MatchResult;

typedef struct {
    int score;
    size_t id;
} QueryScore;


typedef struct {
    bool match_files;
    bool match_dirs;
    bool match_symlinks;
} Args;

bool does_match(int argc, const char **argv, const char *string);
int calculate_score(const char *path, int times_visited, int64_t timestamp, int argc, const char **argv);
MatchResult find_best_match(DB *db, int argc, const char **argv, Args args);
MatchResult match(int argc, const char **argv);
#endif
