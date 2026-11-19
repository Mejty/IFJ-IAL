CC = gcc
CFLAGS = -std=c23 -Wall -Wextra -pedantic -O2 -Iinclude -Isrc -I.
TARGET = ifj26
OBJS = ast.o bst.o buffer.o ll.o main.o parser.o psa.o scanner.o scope_manager.o stack.o symtable.o
HEADERS = $(wildcard *.h include/*.h src/*.h)

vpath %.c . src

build: $(TARGET)

${TARGET}: ${OBJS}
	${CC} ${CFLAGS} -o $@ $^

%.o: %.c ${HEADERS}
	${CC} ${CFLAGS} -c -o $@ $<

zip:
	zip xpoledm00.zip src/* include/*.h Makefile dokumentace.pdf rozdeleni rozsireni

clean:
	rm -f ${TARGET} *.o *.zip

.PHONY: build zip clean
