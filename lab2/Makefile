CC = gcc
CFLAGS = -Wall -std=c17
AR = ar
ARFLAGS = rcs

LIBRARY = collatz
DRIVER = main

.PHONY: all clean

all: static

lib${LIBRARY}.a: ${LIBRARY}.o
	$(AR) $(ARFLAGS) $@ $^

${LIBRARY}.o: ${LIBRARY}.c ${LIBRARY}.h
	$(CC) $(CFLAGS) -fPIC -c ${LIBRARY}.c -o ${LIBRARY}.o

static: ${DRIVER}.o lib${LIBRARY}.a
	$(CC) $(CFLAGS) ${DRIVER}.o lib${LIBRARY}.a -o ${DRIVER}

${DRIVER}.o: ${DRIVER}.c ${LIBRARY}.h
	$(CC) $(CFLAGS) -c ${DRIVER}.c -o ${DRIVER}.o

lib${LIBRARY}.so.1: ${LIBRARY}.o
	$(CC) -shared -Wl,-soname,lib${LIBRARY}.so -o lib${LIBRARY}.so.1 ${LIBRARY}.o -lc
	ln -s lib${LIBRARY}.so.1 lib${LIBRARY}.so

shared: lib${LIBRARY}.so.1
	$(CC) $(CFLAGS) ${DRIVER}.c -l${LIBRARY} -L ./  -Wl,-rpath,. -o ${DRIVER}

dynamic: ${DRIVER}.c lib${LIBRARY}.so.1
	$(CC) $(CFLAGS) ${DRIVER}.c -D DYNAMIC=1 -o ${DRIVER}

clean:
	rm -f *.o *.a ${DRIVER} *.so*
