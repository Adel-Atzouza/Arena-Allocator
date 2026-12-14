#include "arena.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct ArenaBlock {
  size_t reserved_bytes;
  size_t allocated_bytes;
  struct ArenaBlock *previous_block;
};

struct Arena {
  uint64_t generation;
  uint64_t arena_id;
  ArenaBlock *current_block;
};

static uint64_t next_arena_id = 1;

static int is_power_of_two(size_t x) {
  size_t mask = x - 1;
  return x != 0 && (x & mask) == 0;
}

static unsigned char *arena_block_data(ArenaBlock *block) {
  return (unsigned char *)(block + 1);
}

static void arena_invalidate_marks(Arena *arena) {
  if (arena->arena_id == 0) {
    return;
  }

  if (arena->generation == UINT64_MAX) {
    if (next_arena_id == 0) {
      arena->arena_id = 0;
      return;
    }
    arena->arena_id = next_arena_id++;
    arena->generation = 0;
    return;
  }

  arena->generation++;
}

static ArenaBlock *arena_block_create(size_t capacity) {
  if (capacity > SIZE_MAX - sizeof(ArenaBlock)) {
    return NULL;
  }

  ArenaBlock *arena_block = malloc(sizeof(ArenaBlock) + capacity);
  if (arena_block == NULL) {
    return NULL;
  }

  arena_block->allocated_bytes = 0;
  arena_block->reserved_bytes = capacity;
  arena_block->previous_block = NULL;

  return arena_block;
}

Arena *arena_create(size_t capacity) {
  if (next_arena_id == 0 || // uint64_t overflow check
      capacity == 0) {
    return NULL;
  }

  Arena *arena = malloc(sizeof(*arena));
  if (arena == NULL) {
    return NULL;
  }

  *arena = (Arena){0};

  arena->current_block = arena_block_create(capacity);
  if (arena->current_block == NULL) {
    free(arena);
    return NULL;
  }

  arena->arena_id = next_arena_id;
  next_arena_id++;

  return arena;
}

static void *arena_block_alloc(ArenaBlock *block, size_t size,
                               size_t alignment) {
  if (!is_power_of_two(alignment)) {
    return NULL;
  }

  if (block == NULL) {
    return NULL;
  }

  size_t padding = (alignment - (uintptr_t)(arena_block_data(block) +
                                            block->allocated_bytes)) %
                   alignment;
  size_t remaining_size = block->reserved_bytes - block->allocated_bytes;

  if (size > remaining_size || remaining_size - size < padding) {
    return NULL;
  }

  void *p = arena_block_data(block) + block->allocated_bytes + padding;
  block->allocated_bytes += size + padding;

  return p;
}

static void arena_block_destroy(ArenaBlock *block) { free(block); }

void arena_destroy(Arena *arena) {
  if (arena == NULL) {
    return;
  }

  while (arena->current_block != NULL) {
    ArenaBlock *previous_block = arena->current_block->previous_block;
    arena_block_destroy(arena->current_block);
    arena->current_block = previous_block;
  }

  free(arena);
}

void *arena_alloc(Arena *arena, size_t size, size_t alignment) {
  if (size == 0) {
    return NULL;
  }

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
    arena_block_destroy(new_block);
    return NULL;
  }

  arena->current_block = new_block;
  return p;
}

void *arena_alloc_zero(Arena *arena, size_t size, size_t alignment) {
  void *p = arena_alloc(arena, size, alignment);

  if (p == NULL) {
    return NULL;
  }

  return memset(p, 0, size);
}

void *arena_alloc_array(Arena *arena, size_t element_size, size_t count,
                        size_t alignment) {

  if (element_size == 0 || count == 0) {
    return NULL;
  }

  if (count > SIZE_MAX / element_size) {
    return NULL;
  }

  return arena_alloc(arena, count * element_size, alignment);
}

void *arena_alloc_array_zero(Arena *arena, size_t element_size, size_t count,
                             size_t alignment) {
  void *p = arena_alloc_array(arena, element_size, count, alignment);

  if (p == NULL) {
    return NULL;
  }

  return memset(p, 0, element_size * count);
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
  arena_invalidate_marks(arena);
}

ArenaMark arena_mark(Arena *arena) {
  if (arena == NULL || arena->current_block == NULL || arena->arena_id == 0) {
    return (ArenaMark){0};
  }

  return (ArenaMark){.arena_id = arena->arena_id,
                     .generation = arena->generation,
                     .block = arena->current_block,
                     .allocated_bytes = arena->current_block->allocated_bytes};
}

void arena_rewind(Arena *arena, ArenaMark mark) {
  if (arena == NULL || arena->arena_id != mark.arena_id ||
      arena->arena_id == 0 || arena->generation != mark.generation ||
      mark.block == NULL || arena->current_block == NULL) {
    return;
  }

  while (arena->current_block != mark.block) {
    ArenaBlock *previous_block = arena->current_block->previous_block;
    arena_block_destroy(arena->current_block);
    arena->current_block = previous_block;
  }

  arena->current_block->allocated_bytes = mark.allocated_bytes;
  arena_invalidate_marks(arena);
}

void *arena_memdup(Arena *arena, const void *src, size_t size,
                   size_t alignment) {
  if (src == NULL) {
    return NULL;
  }

  void *p = arena_alloc(arena, size, alignment);

  if (p == NULL) {
    return NULL;
  }

  return memcpy(p, src, size);
}

void *arena_memdup_array(Arena *arena, const void *src, size_t element_size,
                         size_t count, size_t alignment) {
  if (src == NULL) {
    return NULL;
  }

  void *p = arena_alloc_array(arena, element_size, count, alignment);

  if (p == NULL) {
    return NULL;
  }

  return memcpy(p, src, element_size * count);
}

char *arena_strndup(Arena *arena, const char *str, size_t n) {
  if (str == NULL) {
    return NULL;
  }

  size_t len = 0;
  while (len < n && str[len] != '\0') {
    len++;
  }

  if (len == SIZE_MAX) {
    return NULL;
  }

  char *new_str = arena_new_array(arena, char, len + 1);
  if (new_str == NULL) {
    return NULL;
  }

  memcpy(new_str, str, len);
  new_str[len] = '\0';

  return new_str;
}

char *arena_strdup(Arena *arena, const char *str) {
  return arena_strndup(arena, str, SIZE_MAX);
}

char *arena_vsprintf(Arena *arena, const char *format, va_list args) {
  if (format == NULL) {
    return NULL;
  }

  va_list args_copy_len;
  va_list args_copy;

  va_copy(args_copy_len, args);
  va_copy(args_copy, args);

  int len = vsnprintf(NULL, 0, format, args_copy_len);
  va_end(args_copy_len);

  if (len < 0) {
    va_end(args_copy);
    return NULL;
  }

  size_t size = (size_t)len + 1;

  char *p = arena_new_array(arena, char, size);
  if (p == NULL) {
    va_end(args_copy);
    return NULL;
  }

  len = vsnprintf(p, size, format, args_copy);
  va_end(args_copy);

  if (len < 0 || (size_t)len >= size) {
    return NULL;
  }

  return p;
}

char *arena_sprintf(Arena *arena, const char *format, ...) {
  va_list args;
  va_start(args, format);

  char *f = arena_vsprintf(arena, format, args);

  va_end(args);
  return f;
}

// Arena Statistics

ArenaStats arena_get_stats(const Arena *arena) {
  ArenaStats stats = {0};
  if (arena == NULL) {
    return stats;
  }

  const ArenaBlock *block = arena->current_block;

  while (block != NULL) {
    stats.allocated_bytes += block->allocated_bytes;
    stats.reserved_bytes += block->reserved_bytes;
    stats.block_count++;

    block = block->previous_block;
  }

  return stats;
}
