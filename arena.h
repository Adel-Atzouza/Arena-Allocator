#pragma once
#include <stddef.h>

typedef struct {
    unsigned char *starting_address;
    size_t reserved_bytes;
    size_t allocated_bytes;
} Arena;

Arena arena_create(size_t capacity);
void *arena_alloc(Arena *arena, size_t size, size_t alignment);
void arena_reset(Arena *arena);
void arena_destroy(Arena *arena);
