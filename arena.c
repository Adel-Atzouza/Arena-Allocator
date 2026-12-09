#include "arena.h"
#include <stdio.h>
#include <stdlib.h>

Arena arena_create(size_t capacity) {
  Arena arena = {0};

  arena.starting_address = malloc(capacity);

  if (arena.starting_address == NULL) {
    return arena;
  }

  arena.reserved_bytes = capacity;

  return arena;
}

void *arena_alloc(Arena *arena, size_t size, size_t alignment) {
  if (arena == NULL || arena->starting_address == NULL) {
    return NULL;
  }

  size_t padding = (alignment - arena->allocated_bytes) % alignment;
  size_t remaining_size = arena->reserved_bytes - arena->allocated_bytes;

  if (size > remaining_size || remaining_size - size < padding) {
    return NULL;
  }

  void *p = arena->starting_address + arena->allocated_bytes + padding;
  arena->allocated_bytes += size + padding;

  return p;
}

void arena_reset(Arena *arena) {
  if (arena == NULL) {
    return;
  }

  arena->allocated_bytes = 0;
}

void arena_destroy(Arena *arena) {
  if (arena == NULL) {
    return;
  }

  free(arena->starting_address);
  arena->starting_address = NULL;
  arena->reserved_bytes = 0;
  arena->allocated_bytes = 0;
}
