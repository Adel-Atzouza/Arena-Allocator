#pragma once
#include <stddef.h>

typedef struct ArenaBlock {
  size_t reserved_bytes;
  size_t allocated_bytes;
  struct ArenaBlock *previous_block;
  unsigned char *starting_address;
} ArenaBlock;

typedef struct {
  unsigned int generation;
  ArenaBlock *current_block;
} Arena;

typedef struct {
  unsigned int generation;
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
