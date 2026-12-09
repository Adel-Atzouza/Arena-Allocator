#include "arena.h"
#include <stdio.h>

int main(void) {
  Arena arena = arena_create(1024);

  int *a = arena_alloc(&arena, sizeof(int));
  *a = 10;

  int *b = arena_alloc(&arena, sizeof(int));
  *b = 12;

  printf("sum: %d", *a + *b);
  arena_destroy(&arena);

  return 0;
}
