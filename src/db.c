#include <stdio.h>
#include "sqlite3.h"
#include <time.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "db.h"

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
void DB_delete(DB *db, int id) {
    const char *sql = "DELETE FROM queries WHERE id = ?;";
    sqlite3_stmt *stmt;

    if (sqlite3_prepare_v2(db->db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        printf("%s", sqlite3_errmsg(db->db));
        fflush(stdout);
        abort();
    }
    sqlite3_bind_int(stmt, 1, id);
    if (sqlite3_step(stmt) != SQLITE_DONE) {
        printf("%s", sqlite3_errmsg(db->db));
        fflush(stdout);
        abort();
    }
    sqlite3_finalize(stmt);
}
