#ifndef ARENA_H
#define ARENA_H
typedef struct {
    int8_t *data;
    size_t head;
    size_t capacity;
} Arena;

void Arena_init(Arena *arena, size_t capacity) {
    arena->data = malloc(capacity);
    arena->head = 0;
    arena->capacity = capacity;
}
Arena make_Arena(size_t capacity) {
    Arena arena;
    Arena_init(&arena, capacity);
    return arena;
}
void Arena_free(Arena *arena) {
    free(arena->data);
}
void *Arena_alloc(Arena *arena, size_t size) {
    void *ptr = arena->data + arena->head;
    arena->head += size;
    return ptr;
}
#endif
