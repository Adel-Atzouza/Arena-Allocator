#pragma once
#include <stdalign.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#define arena_new(arena, type) arena_alloc((arena), sizeof(type), alignof(type))
#define arena_new_array(arena, type, count)                                    \
  arena_alloc_array((arena), sizeof(type), (count), alignof(type))

#define arena_new_zero(arena, type)                                            \
  arena_alloc_zero((arena), sizeof(type), alignof(type))
#define arena_new_array_zero(arena, type, count)                               \
  arena_alloc_array_zero((arena), sizeof(type), (count), alignof(type))

#define arena_dup(arena, type, src)                                            \
  arena_memdup((arena), (src), sizeof(type), alignof(type))
#define arena_dup_array(arena, type, src, count)                               \
  arena_memdup_array((arena), (src), sizeof(type), (count), alignof(type))

typedef struct ArenaBlock ArenaBlock;
typedef struct Arena Arena;

typedef struct {
  uint64_t generation;
  uint64_t arena_id;
  ArenaBlock *block;
  size_t allocated_bytes;
} ArenaMark;

typedef struct {
  size_t allocated_bytes;
  size_t reserved_bytes;
  size_t block_count;
} ArenaStats;

Arena *arena_create(size_t capacity);

void *arena_alloc(Arena *arena, size_t size, size_t alignment);
void *arena_alloc_zero(Arena *arena, size_t size, size_t alignment);

void *arena_alloc_array(Arena *arena, size_t element_size, size_t count,
                        size_t alignment);
void *arena_alloc_array_zero(Arena *arena, size_t element_size, size_t count,
                             size_t alignment);

void arena_reset(Arena *arena);
void arena_destroy(Arena *arena);

ArenaMark arena_mark(Arena *arena);
void arena_rewind(Arena *arena, ArenaMark mark);

char *arena_strndup(Arena *arena, const char *str, size_t n);
char *arena_strdup(Arena *arena, const char *str);

void *arena_memdup(Arena *arena, const void *src, size_t size,
                   size_t alignment);
void *arena_memdup_array(Arena *arena, const void *src, size_t size,
                         size_t count, size_t alignment);

char *arena_vsprintf(Arena *arena, const char *format, va_list args)
    __attribute__((format(printf, 2, 0)));
char *arena_sprintf(Arena *arena, const char *format, ...)
    __attribute__((format(printf, 2, 3)));

ArenaStats arena_get_stats(const Arena *arena);
