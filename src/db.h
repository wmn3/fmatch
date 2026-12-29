#include <stdio.h>
#include <time.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "sqlite3.h"

#include "utils.h"

#ifndef DB_H
#define DB_H
typedef struct {
    sqlite3 *db;
} DB;


typedef struct {
    int id;
    char *path;
    int times_visited;
    time_t last_visited;
    EntryType type;
} Query;

void DB_open(DB *db);
int64_t DB_create_query(DB *db, Query query);
size_t DB_count_queries(DB *db);
void DB_close(DB *db);
void DB_read_all_queries(DB *db);
int DB_id_from_path(DB *db, const char *path);
Query DB_get(DB *db, int id);
void DB_delete(DB *db, int id);
void visit(const char *path, EntryType entry_type);
void purge();
void queries();
#endif
