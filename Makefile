all: main

main: main.c
	clang main.c external/sqlite3/sqlite3.c -Isqlite3 -lpthread -ldl
