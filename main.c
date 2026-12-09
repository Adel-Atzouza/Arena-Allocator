#include "arena.h"
#include <assert.h>
#include <stdalign.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
  Arena arena = arena_create(1024);

  int *a = arena_alloc(&arena, sizeof(int), alignof(int));
  assert(a != NULL);
  *a = 10;

  int *b = arena_alloc(&arena, sizeof(int), alignof(int));
  assert(b != NULL);
  *b = 12;

  printf("sum: %d", *a + *b);

  void *c = arena_alloc(&arena, 8, 8);
  void *d = arena_alloc(&arena, 16, 16);
  void *e = arena_alloc(&arena, 64, 64);

  assert(c != NULL);
  assert(d != NULL);
  assert(e != NULL);
  

  assert((uintptr_t)c % 8 == 0);
  assert((uintptr_t)e % 64 == 0);

  assert(*a == 10);
  assert(*b == 12);

  size_t previous_offset = arena.allocated_bytes;

  void *t = arena_alloc(&arena, 2048, alignof(int));

  assert(t == NULL);
  assert(previous_offset == arena.allocated_bytes);
  
  arena_destroy(&arena);

  return 0;
}
