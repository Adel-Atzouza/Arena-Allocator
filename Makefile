run:
	gcc -Wall -Wextra -g -fsanitize=address,undefined main.c arena.c -o arena && ./arena
