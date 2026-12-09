.PHONY: run test

run:
	gcc -Wall -Wextra -g -fsanitize=address,undefined main.c arena.c -o arena
	./arena

test:
	gcc -Wall -Wextra -g -fsanitize=address,undefined test_arena.c arena.c -o test_arena
	./test_arena
