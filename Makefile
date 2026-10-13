CC=gcc
CFLAGS=-Wall -Wextra -pedantic -std=c11

final: main.o fonctions.o
	$(CC) $(CFLAGS) main.o fonctions.o -o final

main.o: main.c fonctions.h
	$(CC) $(CFLAGS) -c main.c -o main.o

fonctions.o: fonctions.c fonctions.h
	$(CC) $(CFLAGS) -c fonctions.c -o fonctions.o

clean:
	rm -f *.o final
