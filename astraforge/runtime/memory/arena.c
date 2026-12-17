#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct AstraArena {
    uint8_t* buffer;
    size_t capacity;
    size_t offset;
} AstraArena;

AstraArena* astra_arena_create(size_t capacity) {
    AstraArena* arena = (AstraArena*)malloc(sizeof(AstraArena));
    if (!arena) return NULL;
    arena->buffer = (uint8_t*)malloc(capacity);
    if (!arena->buffer) {
        free(arena);
        return NULL;
    }
    arena->capacity = capacity;
    arena->offset = 0;
    return arena;
}

void* astra_arena_alloc(AstraArena* arena, size_t size, size_t align) {
    if (!arena || align == 0) return NULL;
    size_t aligned = (arena->offset + (align - 1)) & ~(align - 1);
    if (aligned + size > arena->capacity) return NULL;
    void* ptr = arena->buffer + aligned;
    memset(ptr, 0, size);
    arena->offset = aligned + size;
    return ptr;
}

void astra_arena_reset(AstraArena* arena) {
    if (arena) arena->offset = 0;
}

void astra_arena_destroy(AstraArena* arena) {
    if (!arena) return;
    free(arena->buffer);
    free(arena);
}
