CC = gcc
CFLAGS = -Wall -Wextra -Werror -pedantic -std=c11 -O2
LDFLAGS = -lm
ASAN_FLAGS = -Wall -Wextra -Werror -pedantic -std=c11 -g -O1 -fsanitize=address,undefined

.PHONY: all test bench clean

all: final

final: main.o fonctions.o
	$(CC) $(CFLAGS) main.o fonctions.o -o final $(LDFLAGS)

main.o: main.c fonctions.h
	$(CC) $(CFLAGS) -c main.c -o main.o

fonctions.o: fonctions.c fonctions.h
	$(CC) $(CFLAGS) -c fonctions.c -o fonctions.o

test: tests/test_hash.c fonctions.c fonctions.h
	$(CC) $(ASAN_FLAGS) tests/test_hash.c fonctions.c -o test_runner $(LDFLAGS)
	./test_runner

bench: final
	./final --stats
	./final --benchmark

clean:
	rm -f *.o final test_runner
