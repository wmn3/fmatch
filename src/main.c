#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <assert.h>
#include "sqlite3.h"
#include "db.h"
#include "match.h"
#include "data.h"

const char *kInitBash =
"f() {\n"
"   cd \"$(fmatch match $@)\"\n"
"}";

int main(int argc, const char **argv) {
    if (argc == 1) {
        printf("No arguments provided");
        return 0;
    }

    if (strcmp(argv[1], "init") == 0) {
        if (argc < 3) {
            printf("shell name not provided");
            return 1;
        }
        
        if (strcmp(argv[2], "bash") == 0 || strcmp(argv[2], "zsh") == 0) {
            printf("%s", kInitBash);
        }
    } else if (strcmp(argv[1], "match") == 0) {
        if (argc < 3) {
            fprintf(stderr, "No match");
            return 0;
        }
        MatchResult match_result = match(argc, argv);
        if (match_result.is_found) {
            printf("%s", match_result.path);
            fflush(stdout);
            free(match_result.path);
        } else {
            printf("No match");
        }
    } else if (strcmp(argv[1], "queries") == 0) {
        DB db;
        DB_open(&db, kTempPath);
        DB_read_all_queries(&db);
        DB_close(&db);
    } else if (strcmp(argv[1], "purge") == 0) {
        DB db;
        DB_open(&db, kTempPath);
        DB_reset(&db);
        DB_close(&db);
    } else if (strcmp(argv[1], "help") == 0 || strcmp(argv[1], "--help") == 0) {
        printf("%s", kHelp);
    } else if (strcmp(argv[1], "version") == 0 || strcmp(argv[1], "--version") == 0) {
        printf("fmatch version %s", kVersion);
    } else {
        printf("No such command");
    }
    return 0;
}
