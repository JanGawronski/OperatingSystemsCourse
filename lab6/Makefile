CC = gcc
CFLAGS = -Wall -std=c17

.PHONY: all clean

all: zad1 sender receiver

zad1: zad1.c
	$(CC) $(CFLAGS) -o $@ $^

receiver: receiver.c
	$(CC) $(CFLAGS) -o $@ $^

sender: sender.c
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f zad1 receiver sender