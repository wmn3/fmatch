#include <stdio.h>
#include <dirent.h>
#include <time.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "sqlite3.h"
#include "utils.h"

#include "db.h"

void DB_open(DB *db) {
    char *db_path = expand_home("~/.local/share/fmatch/fmatch.db");
    char *db_dir = expand_home("~/.local/share/fmatch");
    mkdirs(db_dir);
    if (sqlite3_open(db_path, &db->db) != SQLITE_OK) {
        printf("%s", sqlite3_errmsg(db->db));
        fflush(stdout);
        abort();
    }
    free(db_dir);
    free(db_path);

    const char *create_sql = 
        "CREATE TABLE IF NOT EXISTS queries ("
            "id INTEGER PRIMARY KEY,"
            "path TEXT,"
            "times_visited INTEGER,"
            "timestamp INT64,"
            "entry_type INT"
        ");";
    /* Types: 
     * 0 - file
     * 1 - dir
     * 2 - symlink
     */
    char *err_msg = NULL;
    assert(sqlite3_exec(db->db, create_sql, NULL, NULL, &err_msg) == SQLITE_OK);
}
int64_t DB_create_query(DB *db, Query query) {
    const char *insert_sql = "INSERT INTO queries (path, times_visited, timestamp, entry_type) VALUES (?, ?, ?, ?);";

    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db->db, insert_sql, -1, &stmt, NULL) != SQLITE_OK) {
        printf("Fumble in DB_create_query: %s \n", sqlite3_errmsg(db->db));
        return -1;
    }
    sqlite3_bind_text(stmt, 1, query.path, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, query.times_visited);
    sqlite3_bind_int64(stmt, 3, (int64_t)query.last_visited);
    sqlite3_bind_int(stmt, 4, query.type);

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
void DB_close(DB *db) {
    sqlite3_close(db->db);
    db->db = NULL;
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
    const char *select_sql = "SELECT path, times_visited, timestamp, entry_type FROM queries WHERE id = ?";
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
        query.last_visited = (time_t)sqlite3_column_int64(stmt, 2);
        query.type = (int)sqlite3_column_int(stmt, 3);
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

void visit(const char *path, EntryType entry_type) {
    DB db;
    DB_open(&db);
    int64_t id = DB_id_from_path(&db, path);
    if (id == -1) {
        Query query;
        query.path = path;
        query.times_visited = 1;
        query.type = (int)entry_type;
        time_t now;
        ctime(&now);
        query.last_visited = (int64_t)now;
        id = DB_create_query(&db, query);
    } else {
        const char *sql_update = "UPDATE queries SET times_visited = times_visited + 1, timestamp = ? WHERE id = ?;";

        //sqlite3_exec(db.db, "BEGIN TRANSACTION;", NULL, NULL, NULL);
        sqlite3_stmt *stmt;
        int rc = sqlite3_prepare_v2(db.db, sql_update, -1, &stmt, NULL);
        if (rc != SQLITE_OK) {
            printf("%s", sqlite3_errmsg(db.db));
            fflush(stdout);
            abort();
        }
        time_t now;
        ctime(&now);
        sqlite3_bind_int64(stmt, 1, (int64_t)now);
        sqlite3_bind_int(stmt, 2, id);
        
        rc = sqlite3_step(stmt);
        if (rc != SQLITE_OK && rc != SQLITE_DONE) {
            printf("%s", sqlite3_errmsg(db.db));
            fflush(stdout);
            abort();
        }
        sqlite3_finalize(stmt);
        //sqlite3_exec(db.db, "COMMIT;", NULL, NULL, NULL);
    }
    DB_close(&db);
}
void purge() {
    DB db;
    DB_open(&db);
    const char *delete_sql = "DELETE FROM queries";
    char *err_msg = NULL;
    if (sqlite3_exec(db.db, delete_sql, NULL, NULL, &err_msg) != SQLITE_OK) {
        printf("%s", sqlite3_errmsg(db.db));
    }
    DB_close(&db);
}
void queries() {
    DB db;
    DB_open(&db);
    const char *select_sql = "SELECT path, times_visited, timestamp, entry_type FROM queries;";

    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db.db, select_sql, -1, &stmt, NULL) != SQLITE_OK) {
        printf("%s", sqlite3_errmsg(db.db));
        return;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *path = (const char *)sqlite3_column_text(stmt, 0);
        int times_visited = sqlite3_column_int(stmt, 1);
        time_t last_visited = sqlite3_column_int64(stmt, 2);
        EntryType type = (int)sqlite3_column_int(stmt, 3);

        struct tm *local_time = localtime(&last_visited);
        char buffer[64];
        strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", local_time);
        printf("path: \"%s\", times_visited: \"%d\", last_visited: %s, timestamp: %lld, type: ", path, times_visited, buffer, (long long)last_visited);
        if (type == EntryFile) {
            printf("file\n");
        } else if (type == EntryDir) {
            printf("dir\n");
        } else if (type == EntrySymlink) {
            printf("symlink\n");
        } else if (type == EntryNotPresent) {
            printf("not present\n");
        }
    }
    sqlite3_finalize(stmt);
    DB_close(&db);
}
