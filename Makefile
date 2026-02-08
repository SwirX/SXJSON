CC = gcc
CFLAGS = -Wall -Wextra -Iinclude -Ilib/sxlist -Ilib/sxfs -g

# Source files
SRC = src/sxjson.c lib/sxlist/dynamic_list.c lib/sxfs/sxfs.c
OBJ = $(SRC:.c=.o)

# Library name
LIB_NAME = libsxjson.a

# Example
EXAMPLE_SRC = examples/main.c
EXAMPLE_BIN = example

# Test
TEST_SRC = tests/test_sxjson.c
TEST_BIN = run_tests

.PHONY: all clean lib example test

all: lib example test

lib: $(LIB_NAME)

$(LIB_NAME): $(OBJ)
	ar rcs $@ $^

example: $(EXAMPLE_BIN)

$(EXAMPLE_BIN): $(EXAMPLE_SRC) $(LIB_NAME)
	$(CC) $(CFLAGS) -o $@ $^ -L. -lsxjson

test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): $(TEST_SRC) $(LIB_NAME)
	$(CC) $(CFLAGS) -o $@ $^ -L. -lsxjson

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(LIB_NAME) $(EXAMPLE_BIN) $(TEST_BIN)
