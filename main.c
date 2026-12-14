#include "arena.h"
#include <assert.h>
#include <stdalign.h>
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>

int main(void) {
  Arena *arena = arena_create(1024);
  if (arena == NULL) {
      return 1;
  }
  
  int *a = arena_new(arena, int);
  assert(a != NULL);
  *a = 10;

  int *b = arena_alloc(arena, sizeof(int), alignof(int));
  assert(b != NULL);
  *b = 12;

  printf("sum: %d\n", *a + *b);

  void *c = arena_new(arena, void);
  void *d = arena_alloc(arena, 16, 16);
  void *e = arena_alloc(arena, 64, 64);

  char *s = arena_strdup(arena, "Hello world");
  printf("%s \n", s);
  
  assert(c != NULL);
  assert(d != NULL);
  assert(e != NULL);

  assert((uintptr_t)c % 8 == 0);
  assert((uintptr_t)e % 64 == 0);

  assert(*a == 10);
  assert(*b == 12);


  int arr[5] = {1, 2, 3, 4, 6};
  void *p = arena_dup_array(arena, int, arr, 5);
  assert(p != NULL);
  
  void *t = arena_alloc(arena, 2048, alignof(int));

  assert(t != NULL);
  arena_destroy(arena);

  return 0;
}
