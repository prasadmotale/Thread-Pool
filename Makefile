
CC = gcc
CFLAGS = -std=c11 -Wall
LDFLAGS = -pthread

all: tpool

tpool: main.o tpool.o
	$(CC) $(CFLAGS) $^ $(LDFLAGS) -o $@

tpool.o: tpool.c tpool.h task.h
main.o: main.c tpool.h task.h

run: tpool
	./tpool

clean:
	rm -f *.o tpool

