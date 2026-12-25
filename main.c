#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <assert.h>
#include <sys/stat.h>
#include <time.h>
#include "external/sqlite3/sqlite3.h"

// Helper functions
bool dir_exists(const char *path) {
    struct stat info;
    if (stat(path, &info) != 0) {
        return false;
    }
    return S_ISDIR(info.st_mode);
}



typedef struct {
    sqlite3 *db;
} DB;
typedef struct {
    int id;
    char *path;
    int times_visited;
    time_t last_visited;
} Query;

void DB_open(DB *db, const char *path) {
    assert(sqlite3_open(path, &db->db) == SQLITE_OK);

    const char *create_sql = 
        "CREATE TABLE IF NOT EXISTS queries ("
            "id INTEGER PRIMARY KEY,"
            "path TEXT,"
            "times_visited INTEGER,"
            "timestamp INT64"
        ");";
    char *err_msg = NULL;
    assert(sqlite3_exec(db->db, create_sql, NULL, NULL, &err_msg) == SQLITE_OK);
}
int64_t DB_create_query(DB *db, Query query) {
    const char *insert_sql = "INSERT INTO queries (path, times_visited, timestamp) VALUES (?, ?, ?);";

    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db->db, insert_sql, -1, &stmt, NULL) != SQLITE_OK) {
        printf("Fumble: %s", sqlite3_errmsg(db->db));
        return -1;
    }
    sqlite3_bind_text(stmt, 1, query.path, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, query.times_visited);
    sqlite3_bind_int64(stmt, 3, (int64_t)query.last_visited);

    int rc = sqlite3_step(stmt);
    if (rc == SQLITE_DONE) {
        sqlite3_finalize(stmt);
        return sqlite3_last_insert_rowid(db->db);
    }
    assert(0);
}
size_t DB_count_queries(DB *db) {
    sqlite3_stmt *stmt;
    const char *count_sql = "SELECT COUNT(*) FROM queries";
    sqlite3_prepare_v2(db->db, count_sql, -1, &stmt, NULL);

    size_t rows;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        rows = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return rows;
}
void DB_reset(DB *db) {
    const char *delete_sql = "DELETE FROM queries";
    char *err_msg = NULL;
    if (sqlite3_exec(db->db, delete_sql, NULL, NULL, &err_msg) != SQLITE_OK) {
        printf("%s", sqlite3_errmsg(db->db));
    }
}
void DB_close(DB *db) {
    sqlite3_close(db->db);
    db->db = NULL;
}
void DB_read_all_queries(DB *db) {
    const char *select_sql = "SELECT path, times_visited, timestamp FROM queries;";

    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db->db, select_sql, -1, &stmt, NULL) != SQLITE_OK) {
        printf("%s", sqlite3_errmsg(db->db));
        return;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *path = (const char *)sqlite3_column_text(stmt, 0);
        int times_visited = sqlite3_column_int(stmt, 1);
        int64_t timestamp = sqlite3_column_int(stmt, 2);
        printf("path: \"%s\", times_visited: \"%d\"\n", path, times_visited);
    }
}
int DB_id_from_path(DB *db, const char *path) {
    const char *select_sql = "SELECT id FROM queries WHERE path = ?";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db->db, select_sql, -1, &stmt, NULL) != SQLITE_OK) {
        printf("%s", sqlite3_errmsg(db->db));
        return -1;
    }
    sqlite3_bind_text(stmt, 1, path, -1, NULL);

    int rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        sqlite3_finalize(stmt);
        return id;
    } else if (rc == SQLITE_DONE) {
        sqlite3_finalize(stmt);
        return -1;
    }
    printf("%s", sqlite3_errmsg(db->db));
    abort();
}
Query DB_get(DB *db, int id) {
    const char *select_sql = "SELECT path, times_visited, timestamp FROM queries WHERE id = ?";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db->db, select_sql, -1, &stmt, NULL) != SQLITE_OK) {
        printf("%s", sqlite3_errmsg(db->db));
        fflush(stdout);
        abort();
    }
    sqlite3_bind_int(stmt, 1, id);
    Query query;
    int rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW || rc == SQLITE_DONE) {
        const char *path = (const char *)sqlite3_column_text(stmt, 0);
        assert(path != NULL);
        query.path = strdup(path);
        query.times_visited = sqlite3_column_int(stmt, 1);
        query.last_visited = (time_t)sqlite3_column_int(stmt, 2);
        sqlite3_finalize(stmt);
    } else {
        printf("Fumble: %s", sqlite3_errmsg(db->db));
        fflush(stdout);
        abort();
    }
    return query;
}

int rstrstr(const char *from, int offset, const char *substring) {
    int i = offset;
    while (i >= 0) {
        bool is_matching = true;
        size_t k = 0;
        while (substring[k]) {
            if (from[i + k] != substring[k]) {
                is_matching = false;
            }
            k++;
        }
        if (is_matching) {
            return i;
        }
        i--;
    }
    return -1;
}

bool match_query(int argc, const char **argv, const char *string) {
    assert(argc > 1);
    int offset = strlen(string) - 1;
    for (size_t i = argc - 1; i > 0; i--) {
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
    if (!match_query(argc, argv, path)) {
        return 0;
    }
    return times_visited;
}
struct MatchResult {
    bool is_found;
    char *path;
};
struct MatchResult find_best_match(DB *db, int argc, const char **argv) {
    const char *select_sql = "SELECT id, path, times_visited, timestamp FROM queries;";

    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db->db, select_sql, -1, &stmt, NULL) != SQLITE_OK) {
        printf("%s", sqlite3_errmsg(db->db));
        fflush(stdout);
    }

    //size_t rows = DB_count_queries(db);
    //int *scores = malloc(rows * sizeof(int));

    int best_match_id = -1;
    int best_score = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        const char *path = (const char *)sqlite3_column_text(stmt, 1);
        int times_visited = sqlite3_column_int(stmt, 2);
        int64_t timestamp = sqlite3_column_int(stmt, 3);
        int score = calculate_score(path, times_visited, timestamp, argc, argv);
        //printf("id: %d, path: \"%s\", times_visited: \"%d\"\n", id, path, times_visited);
        if (score > best_score) {
            best_match_id = id;
            best_score = score;
        }
    }
    sqlite3_finalize(stmt);

    if (best_score == 0) {
        struct MatchResult match_result;
        match_result.is_found = false;
        return match_result;
    }

    struct MatchResult match_result;
    match_result.path = DB_get(db, best_match_id).path;
    match_result.is_found = true;
    return match_result;
}


const char *kHelp = "fumble matcher";
const char *kVersion = "-0.67";

// commands
struct MatchResult match(int argc, const char **argv) {
    if (argc > 2) {
        if (strcmp(argv[2], ".") == 0 || strcmp(argv[2], "..") == 0 || strcmp(argv[2], "~") == 0) {
            char *str = malloc(strlen(argv[2]) + 1);
            strcpy(str, argv[2]);
            struct MatchResult match_result;
            match_result.path = str;
            match_result.is_found = true;
            return match_result;
        } else  if (dir_exists(argv[2])) {
            DB db;
            DB_open(&db, "queries.db");
            char *full_path = realpath(argv[2], NULL);
            int64_t id = DB_id_from_path(&db, full_path);
            if (id == -1) {
                Query query;
                query.path = full_path;
                query.times_visited = 1;
                time_t now;
                ctime(&now);
                query.last_visited = 1;
                id = DB_create_query(&db, query);
            }
            DB_close(&db);
            struct MatchResult match_result;
            match_result.path = full_path;
            match_result.is_found = true;
            return match_result;
        }
        DB db;
        DB_open(&db, "queries.db");
        return find_best_match(&db, argc, argv);
    }
    struct MatchResult match_result;
    match_result.is_found = false;
    return match_result;
}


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
        DB_open(&db, "queries.db");
        DB_read_all_queries(&db);
        DB_close(&db);
    } else if (strcmp(argv[1], "purge") == 0) {
        DB db;
        DB_open(&db, "queries.db");
        DB_reset(&db);
        DB_close(&db);
    } else if (strcmp(argv[1], "help") == 0 || strcmp(argv[1], "--help") == 0) {
        printf("%s", kHelp);
    } else if (strcmp(argv[1], "version") == 0 || strcmp(argv[1], "--version") == 0) {
        printf("fmatch version %s", kVersion);
    }
    return 0;
}
