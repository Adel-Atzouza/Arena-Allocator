#include "arena.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static int is_power_of_two(size_t x) {
  size_t mask = x - 1;
  return x != 0 && (x & mask) == 0;
}

static ArenaBlock *arena_block_create(size_t capacity) {
  ArenaBlock *arena_block = malloc(sizeof(ArenaBlock));
  if (arena_block == NULL) {
    return NULL;
  }

  arena_block->starting_address = malloc(capacity);
  if (arena_block->starting_address == NULL) {
    free(arena_block);
    return NULL;
  }

  arena_block->allocated_bytes = 0;
  arena_block->reserved_bytes = capacity;
  arena_block->previous_block = NULL;

  return arena_block;
}

Arena arena_create(size_t capacity) {
  Arena arena = {0};

  if (capacity == 0) {
    return arena;
  }

  arena.current_block = arena_block_create(capacity);

  return arena;
}

static void *arena_block_alloc(ArenaBlock *block, size_t size,
                               size_t alignment) {
  if (!is_power_of_two(alignment)) {
    return NULL;
  }

  if (block == NULL || block->starting_address == NULL) {
    return NULL;
  }

  size_t padding = (alignment - (uintptr_t)(block->starting_address +
                                            block->allocated_bytes)) %
                   alignment;
  size_t remaining_size = block->reserved_bytes - block->allocated_bytes;

  if (size > remaining_size || remaining_size - size < padding) {
    return NULL;
  }

  void *p = block->starting_address + block->allocated_bytes + padding;
  block->allocated_bytes += size + padding;

  return p;
}

void *arena_alloc(Arena *arena, size_t size, size_t alignment) {
  if (!is_power_of_two(alignment)) {
    return NULL;
  }

  if (arena == NULL || arena->current_block == NULL) {
    return NULL;
  }

  void *p = arena_block_alloc(arena->current_block, size, alignment);

  if (p != NULL) {
    return p;
  }

  size_t current_size = arena->current_block->reserved_bytes;
  size_t new_size =
      current_size < SIZE_MAX / 2 ? current_size * 2 : current_size;

  while (new_size < size || alignment - 1 > (new_size - size)) {
    if (new_size > SIZE_MAX / 2) {
      return NULL;
    }

    new_size *= 2;
  }

  ArenaBlock *new_block = arena_block_create(new_size);
  if (new_block == NULL) {
    return NULL;
  }

  new_block->previous_block = arena->current_block;
  p = arena_block_alloc(new_block, size, alignment);

  if (p == NULL) {
    free(p);
    return NULL;
  }

  arena->current_block = new_block;
  return p;
}

static void arena_block_destroy(ArenaBlock *block) {
  if (block == NULL) {
    return;
  }

  free(block->starting_address);
  free(block);
}

void arena_destroy(Arena *arena) {
  if (arena == NULL) {
    return;
  }

  while (arena->current_block != NULL) {
    ArenaBlock *previous_block = arena->current_block->previous_block;
    arena_block_destroy(arena->current_block);
    arena->current_block = previous_block;
  }
}

void arena_reset(Arena *arena) {
  if (arena == NULL || arena->current_block == NULL) {
    return;
  }

  while (arena->current_block->previous_block != NULL) {
    ArenaBlock *previous_block = arena->current_block->previous_block;
    arena_block_destroy(arena->current_block);
    arena->current_block = previous_block;
  }

  arena->current_block->allocated_bytes = 0;
  arena->generation++;
}

ArenaMark arena_mark(Arena *arena) {
  if (arena == NULL || arena->current_block == NULL) {
    return (ArenaMark){0};
  }

  return (ArenaMark){arena->generation, arena, arena->current_block,
                     arena->current_block->allocated_bytes};
}

void arena_rewind(Arena *arena, ArenaMark mark) {
  if (arena == NULL || arena != mark.owner ||
      arena->generation != mark.generation || mark.block == NULL ||
      arena->current_block == NULL) {
    return;
  }

  while (arena->current_block != mark.block) {
    ArenaBlock *previous_block = arena->current_block->previous_block;
    arena_block_destroy(arena->current_block);
    arena->current_block = previous_block;
  }

  arena->current_block->allocated_bytes = mark.allocated_bytes;
}
