# Doll Script. Bytecode compiler and VM. No Qt.
#   make test

CC      ?= gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -Wno-unused-parameter -O2 -D_POSIX_C_SOURCE=200809L
CPPFLAGS += -Iinclude -Isrc
LDFLAGS += -lm

SRC := src/value.c src/builtin.c src/compile.c src/vm.c
OBJ := $(patsubst src/%.c,build/%.o,$(SRC))

.PHONY: all test clean

all: build/libdoll_script.a

build/libdoll_script.a: $(OBJ)
	ar rcs $@ $(OBJ)

build/%.o: src/%.c include/ds.h src/ds_internal.h
	@mkdir -p build
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

build/test_script: tests/test_script.c build/libdoll_script.a
	$(CC) $(CFLAGS) $(CPPFLAGS) $< -o $@ build/libdoll_script.a $(LDFLAGS)

test: build/test_script
	./build/test_script

clean:
	rm -rf build
