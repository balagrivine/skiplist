#include <stdio.h>
#include <stdlib.h>

#include "skiplist.h"

#define MAX_ARENA_ALOC_CAPACITY (64 * 1024 * 1024)

#define ARENA_MAX_ALIGN _Alignof(max_align_t)

_Static_assert((ARENA_MAX_ALIGN != 0) && ((ARENA_MAX_ALIGN & (ARENA_MAX_ALIGN - 1)) == 0),
               "ARENA_MAX_ALIGN must be a power of two");

#define INVALID_ARGS -1
#define ARENA_CAPACITY_TOO_LARGE -2
#define OUT_OF_MEMORY -3

static size_t arena_header_size(void) {
    return (sizeof(arena_t) + ARENA_MAX_ALIGN - 1) & ~(ARENA_MAX_ALIGN - 1);
}

int arena_init(arena_t** arena, size_t capacity) {
    if (!arena || capacity == 0) {
        return INVALID_ARGS;
    }

    if (capacity > MAX_ARENA_ALOC_CAPACITY) return ARENA_CAPACITY_TOO_LARGE;

    arena_t* new_arena = malloc(capacity + arena_header_size());
    if (!new_arena) return OUT_OF_MEMORY;

    new_arena->capacity = capacity;
    new_arena->offset = 0;
    new_arena->buffer = (uint8_t*)new_arena + arena_header_size();

    *arena = new_arena;
    return 0;
}

void* arena_alloc(arena_t* arena, size_t size, size_t align) {
    if (!arena || !arena->buffer || size == 0 || align == 0) {
        return NULL;
    }

    if (size > arena->capacity) {
        return NULL;
    }

    uintptr_t base = (uintptr_t)(arena->buffer + arena->offset);
    // round memory address (base) up to the nearest multiple of align
    uintptr_t aligned_ptr = (base + (align - 1)) & ~(uintptr_t)(align - 1);
    size_t total_needed = (aligned_ptr - base) + size;

    if (total_needed > arena->capacity - arena->offset) {
        return NULL;
    }

    arena->offset += total_needed;
    return (void*)aligned_ptr;
}

void arena_free(arena_t* arena) {
    if (!arena) return;

    arena->offset = 0;
}

void arena_destroy(arena_t** arena) {
    if (!arena || !*arena) {
        return;
    }

    free((*arena));
    *arena = NULL;
}
