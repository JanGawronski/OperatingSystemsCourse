CC = gcc
CFLAGS = -Wall -std=c17

TARGET = flipper

.PHONY: all clean test

all: ${TARGET}

test: $(TARGET)
	./${TARGET} ./art ./output

${TARGET}: ${TARGET}.c
	$(CC) $(CFLAGS) ${TARGET}.c -o ${TARGET}

clean:
	rm -rf ${TARGET} ./output 
