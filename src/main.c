#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <assert.h>
#include "sqlite3.h"


const char *kHelp = "fumble matcher";
const char *kVersion = "-0.67";
const char *kTempPath = "/home/lohman/.local/share/fmatch/queries.db";

#include "db.h"
#include "match.h"


int main(int argc, const char **argv) {
    if (argc == 1) {
        printf("No arguments provided");
        return 0;
    }

    if (strcmp(argv[1], "match") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Fumble: not enough arguments");
            return 0;
        }
        struct MatchResult match_result = match(argc, argv);
        if (match_result.is_found) {
            printf("%s", match_result.path);
            fflush(stdout);
            free(match_result.path);
        } else {
            printf("no match");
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
    }
    return 0;
}
