CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic
TARGET = sed_simplified
SOURCES = main.c operations.c
OBJECTS = $(SOURCES:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET)

main.o: main.c operations.h
	$(CC) $(CFLAGS) -c main.c -o main.o

operations.o: operations.c operations.h
	$(CC) $(CFLAGS) -c operations.c -o operations.o

clean:
	rm -f $(OBJECTS) $(TARGET)

test: $(TARGET)
	@set -e; \
	file=$$(mktemp); \
	trap 'rm -f "$$file"' EXIT; \
	printf 'aba' > "$$file"; \
	./$(TARGET) "$$file" -r a aa; \
	printf 'aabaa' | diff -u - "$$file"; \
	printf 'one\nbad line\ntwo' > "$$file"; \
	./$(TARGET) "$$file" -d bad; \
	printf 'one\ntwo' | diff -u - "$$file"; \
	printf 'a\n\nb' > "$$file"; \
	./$(TARGET) "$$file" -p '> '; \
	printf '> a\n> \n> b' | diff -u - "$$file"; \
	printf 'a\n\nb' > "$$file"; \
	./$(TARGET) "$$file" -s '!'; \
	printf 'a!\n!\nb!' | diff -u - "$$file"; \
	echo 'OK -r -d -p -s'

.PHONY: all clean test
