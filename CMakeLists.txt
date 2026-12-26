cmake_minimum_required(VERSION 3.12)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)


add_library(sqlite3 STATIC external/sqlite3/sqlite3.c)
target_include_directories(sqlite3 PUBLIC external/sqlite3)

project(fmatch LANGUAGES C)
add_executable(fmatch
    src/main.c
    src/match.c
    src/data.c
    src/db.c
    src/utils.c
)

target_link_libraries(fmatch
    PRIVATE sqlite3
)
