#include <assert.h>
#include <dirent.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include <time.h>

#include "db.h"
#include "utils.h"
#include "match.h"


typedef struct {
    int score;
    size_t id;
} QueryScore;

typedef struct {
    bool match_files;
    bool match_dirs;
    bool match_symlinks;

    bool current_dir;
    bool no_save;

    const char **query;
    size_t query_len;
} Args;


bool does_match(int argc, const char **argv, const char *string) {
    int offset = strlen(string) - 1;
    for (int i = argc - 1; i >= 0; i--) {
        offset = rstrstr(string, offset, argv[i]);
        if (offset == -1) {
            return false;
        }

        if (i == argc - 1) {
            if (strstr(string + offset, "/") != NULL) {
                return false;
            }
        }
    }
    return true;
}
int calculate_score(const char *path, int times_visited, int64_t timestamp, int argc, const char **argv) {
    time_t time = timestamp;
    if (!does_match(argc, argv, path)) {
        return 0;
    }
    return times_visited;
}

void find_best_match(Args args) {
    DB db;
    DB_open(&db);
    const char *select_sql = "SELECT id, path, times_visited, timestamp FROM queries;";

    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db.db, select_sql, -1, &stmt, NULL) != SQLITE_OK) {
        printf("%s", sqlite3_errmsg(db.db));
        fflush(stdout);
    }

    size_t rows = DB_count_queries(&db);
    QueryScore *scores = malloc(rows * sizeof(QueryScore));
    size_t scores_index = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        const char *path = (const char *)sqlite3_column_text(stmt, 1);
        int times_visited = sqlite3_column_int(stmt, 2);
        int64_t timestamp = sqlite3_column_int(stmt, 3);
        EntryType entry_type = sqlite3_column_int(stmt, 4);

        if ((entry_type == EntryFile && !args.match_files)
                && (entry_type == EntryDir && !args.match_dirs)
                && (entry_type == EntrySymlink && !args.match_symlinks)) {
            break;
        }


        int score = calculate_score(path, times_visited, timestamp, args.query_len, args.query);
        QueryScore query_score;
        query_score.score = score;
        query_score.id = id;
        scores[scores_index] = query_score;
        scores_index++;
    }
    sqlite3_finalize(stmt);


    char *path = NULL;
    EntryType entry_type;
    while (1) {
        int best_score = 0;
        size_t best_match_id = 0;
        size_t best_match_index = 0;
        for (size_t i = 0; i < rows; i++) {
            if (scores[i].score > best_score) {
                best_match_id = scores[i].id;
                best_match_index = i;
                best_score = scores[i].score;
            }
        }
        if (best_score == 0) {
            break;
        }

        Query query = DB_get(&db, best_match_id);
        EntryType type = get_type(query.path);
        if (type == query.type) {
            path = query.path;
            entry_type = type;
            break;
        }
        scores[best_match_index].score = -1;
        free(query.path);
    }

    for (size_t i = 0; i < rows; i++) {
        if (scores[i].score == -1) {
            DB_delete(&db, scores[i].id);
        }
    }

    DB_close(&db);
    free(scores);

    if (path && !args.no_save) {
        char *full_path = realpath(path, NULL);
        visit(full_path, entry_type);
        free(full_path);
    }
    if (path) {
        printf("%s", path);
        fflush(stdout);
        free(path);
    } else {
        printf("fmatch: no match");
    }
}

void match_current(Args args) {
    DIR *dptr = opendir(".");
    if (dptr == NULL) {
        printf("fmatch: no match");
    }

    struct dirent *entry;
    const char *path = NULL;
    EntryType type = EntryNotPresent;
    while ((entry = readdir(dptr)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        if (!does_match(args.query_len, args.query, entry->d_name)) {
            continue;
        }
        if (entry->d_type == DT_REG && args.match_files) {
            path = entry->d_name;
            type = EntryFile;
        } else if (entry->d_type == DT_DIR && args.match_dirs) {
            path = entry->d_name;
            type = EntryDir;
        } else if (entry->d_type == DT_LNK && args.match_symlinks) {
            path = entry->d_name;
            type = EntrySymlink;
        }
    }
    if (path == NULL) {
        printf("fmatch: no match");
    } else {
        if (!args.no_save) {
            char *full_path = realpath(path, NULL);
            visit(full_path, type);
            free(full_path);
        }
        printf("%s", path);
        fflush(stdout);
    }
    closedir(dptr);
}


void match(int argc, const char **argv) {
    if (argc < 3) {
        printf("%s", "fmatch: no match");
        return;
    }

    Args args;
    args.match_files = false;
    args.match_dirs = false;
    args.match_symlinks = false;

    args.current_dir = false;
    args.no_save = false;

    args.query_len = 0;

    for (size_t i = 2; i < argc; i++) {
        if (strcmp(argv[i], "-f") == 0 || strcmp(argv[i], "--file") == 0) {
            args.match_files = true;
        } else if (strcmp(argv[i], "-d") == 0 || strcmp(argv[i], "--directory") == 0) {
            args.match_dirs = true;
        } else if (strcmp(argv[i], "-s") == 0 || strcmp(argv[i], "--symlink") == 0) {
            args.match_symlinks = true;
        } else if (strcmp(argv[i], "-q") == 0 || strcmp(argv[i], "--query") == 0) {
            args.query_len = argc - i - 1;
            args.query = argv + i + 1;
            break;
        } else if (strcmp(argv[i], "-c") == 0 || strcmp(argv[i], "--current-dir") == 0) {
            args.current_dir = true;
        } else if (strcmp(argv[i], "-n") == 0 || strcmp(argv[i], "--no-save") == 0) {
            args.no_save = true;
        } else {
            args.query_len = argc - i;
            args.query = argv + i;
            break;
        }
    }
    if (args.query_len == 0) {
        printf("fmatch: no match");
    } else if (args.match_dirs && (strcmp(args.query[0], ".") == 0 || strcmp(args.query[0], "..") == 0 || strcmp(args.query[0], "~") == 0)) {
        printf("%s", args.query[0]);
    } else if (args.current_dir) {
        match_current(args);
    } else {
        EntryType type = get_type(args.query[0]);
        if ((type == EntryFile && args.match_files) ||
                (type == EntryDir && args.match_dirs) ||
                (type == EntrySymlink && args.match_symlinks)) {
            char *full_path = realpath(args.query[0], NULL);
            if (!args.no_save) {
                visit(full_path, type);
            }
            printf("%s", args.query[0]);
        } else {
            find_best_match(args);
        }
    }
}
