#include "arena.h"
#include <stdlib.h>

Arena arena_create(size_t capacity) {
  Arena arena = {};

  arena.starting_address = malloc(capacity);
  arena.reserved_bytes = capacity;
  arena.allocated_bytes = 0;

  return arena;
}

void *arena_alloc(Arena *arena, size_t size) {
  size_t remaining_size = arena->reserved_bytes - arena->allocated_bytes;
  
  if (size > remaining_size) {
      return NULL;
  }

  void *p = arena->starting_address + arena->allocated_bytes;
  arena->allocated_bytes += size;

  return p;
}

void arena_reset(Arena *arena) { arena->allocated_bytes = 0; }

void arena_destroy(Arena *arena) {
  free(arena->starting_address);
  arena->starting_address = NULL;
  arena->reserved_bytes = 0;
  arena->allocated_bytes = 0;
}
