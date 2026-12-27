#include <assert.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include "db.h"
#include "utils.h"
#include "match.h"
#include "data.h"

bool does_match(int argc, const char **argv, const char *string) {
    assert(argc > 1);
    int offset = strlen(string) - 1;
    for (size_t i = argc - 1; i > 1; i--) {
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


MatchResult find_best_match(DB *db, int argc, const char **argv, Args args) {
    const char *select_sql = "SELECT id, path, times_visited, timestamp FROM queries;";

    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db->db, select_sql, -1, &stmt, NULL) != SQLITE_OK) {
        printf("%s", sqlite3_errmsg(db->db));
        fflush(stdout);
    }

    size_t rows = DB_count_queries(db);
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


        int score = calculate_score(path, times_visited, timestamp, argc, argv);
        QueryScore query_score;
        query_score.score = score;
        query_score.id = id;
        scores[scores_index] = query_score;
        scores_index++;
    }
    sqlite3_finalize(stmt);


    MatchResult match_result;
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
            match_result.is_found = false;
            break;
        }
        Query query = DB_get(db, best_match_id);
        if (get_type(query.path) == query.type) {
            match_result.path = DB_get(db, best_match_id).path;
            match_result.is_found = true;
            break;
        } else {
            scores[best_match_index].score = -1;
        }
        free(query.path);
    }

    for (size_t i = 0; i < rows; i++) {
        if (scores[i].score == -1) {
            DB_delete(db, scores[i].id);
        }
    }

    free(scores);
    return match_result;
}


MatchResult match(int argc, const char **argv) {
    Args args;
    args.match_files = true;
    args.match_dirs = true;
    args.match_symlinks = false;

    for (size_t i = 2; i < argc; i++) {
        if (strcmp(argv[i], "-f") == 0 || strcmp(argv[i], "--file") == 0) {
            args.match_files = true;
        } else if (strcmp(argv[i], "-d") == 0 || strcmp(argv[i], "--directory") == 0) {
            args.match_dirs = true;
        } else if (strcmp(argv[i], "-s") == 0 || strcmp(argv[i], "--symlink") == 0) {
            args.match_symlinks = true;
        }
    }

    if (argc > 2) {
        if (args.match_dirs && strcmp(argv[2], ".") == 0 || strcmp(argv[2], "..") == 0 || strcmp(argv[2], "~") == 0) {
            char *str = malloc(strlen(argv[2]) + 1);
            strcpy(str, argv[2]);
            MatchResult match_result;
            match_result.path = str;
            match_result.is_found = true;
            return match_result;
        } 
        EntryType type = get_type(argv[2]);
        if ((type == EntryFile && args.match_files) ||
                (type == EntryDir && args.match_dirs) ||
                (type == EntrySymlink && args.match_symlinks)) {
            DB db;
            DB_open(&db, kTempPath);
            char *full_path = realpath(argv[2], NULL);
            int64_t id = DB_id_from_path(&db, full_path);
            if (id == -1) {
                Query query;
                query.path = full_path;
                query.times_visited = 1;
                query.type = (int)type;
                time_t now;
                ctime(&now);
                query.last_visited = (int64_t)now;
                id = DB_create_query(&db, query);
            }
            DB_close(&db);
            MatchResult match_result;
            match_result.path = full_path;
            match_result.is_found = true;
            return match_result;
        }
        DB db;
        DB_open(&db, kTempPath);
        return find_best_match(&db, argc, argv, args);
    }
    MatchResult match_result;
    match_result.is_found = false;
    return match_result;
}
