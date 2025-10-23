CC = gcc
CFLAGS = -Wall -std=c17

.PHONY: all clean

all: client server

client: client.c
	$(CC) $(CFLAGS) -o $@ $^

server: server.c
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f client server