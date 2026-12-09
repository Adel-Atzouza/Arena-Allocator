#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdalign.h>

#define arena_new(arena, type) arena_alloc((arena), sizeof(type), alignof(type))
#define arena_new_array(arena, type, count) arena_alloc_array((arena), sizeof(type), (count), alignof(type))

typedef struct ArenaBlock {
  size_t reserved_bytes;
  size_t allocated_bytes;
  struct ArenaBlock *previous_block;
  unsigned char *starting_address;
} ArenaBlock;

typedef struct {
  uint64_t generation;
  uint64_t arena_id;
  ArenaBlock *current_block;
} Arena;

typedef struct {
  uint64_t generation;
  uint64_t arena_id;
  Arena *owner;
  ArenaBlock *block;
  size_t allocated_bytes;
} ArenaMark;

Arena arena_create(size_t capacity);
void *arena_alloc(Arena *arena, size_t size, size_t alignment);
void arena_reset(Arena *arena);
void arena_destroy(Arena *arena);
ArenaMark arena_mark(Arena *arena);
void arena_rewind(Arena *arena, ArenaMark mark);
void *arena_alloc_array(Arena *arena, size_t element_size, size_t count, size_t alignment);
