# Windows/MinGW: `cc` is often missing from PATH; `gcc` is the usual driver.
ifeq ($(OS),Windows_NT)
  CC ?= gcc
else
  CC ?= cc
endif
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic
CPPFLAGS ?= -I include -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE
LDFLAGS ?=

SRC = src/main.c src/ls.c
OBJ = $(SRC:.c=.o)

TEST_SRC = tests/test_ls.c
TEST_OBJ = tests/test_ls.o

.PHONY: all clean test

all: ls

ls: $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $(OBJ)

src/%.o: src/%.c include/ls.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

tests/test_ls: $(TEST_OBJ) src/ls.o
	$(CC) $(LDFLAGS) -o $@ $(TEST_OBJ) src/ls.o

tests/%.o: tests/%.c include/ls.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

ifeq ($(OS),Windows_NT)
  # Native Windows make runs recipes without Unix sh; `rm` is missing and `del` is a cmd builtin.
  RUN_TEST = tests/test_ls.exe
else
  RUN_TEST = ./tests/test_ls
endif

test: tests/test_ls
	$(RUN_TEST)

ifeq ($(OS),Windows_NT)
clean:
	-cmd /C "del /F /Q ls.exe ls src\main.o src\ls.o tests\test_ls.exe tests\test_ls tests\test_ls.o 2>NUL"
else
clean:
	rm -f ls $(OBJ) tests/test_ls $(TEST_OBJ)
endif
