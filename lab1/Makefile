CC = gcc

CFLAGS = -std=c17 -Wall -g

SRCS = $(wildcard *.c)

TARGET = countdown

.PHONY: all clean

all: $(SRCS)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRCS)

$(TARGET): $(TARGET).c
	$(CC) $(CFLAGS) -o $(TARGET) $(TARGET).c

clean:
	rm -f $(TARGET)