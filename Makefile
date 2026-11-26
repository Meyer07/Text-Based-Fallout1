# txtFallout - a text-only Fallout 1 for the terminal
CC ?= cc
CFLAGS ?= -std=gnu99 -Wall -Wextra -O2 -g -Isrc
DEPFLAGS := -MMD -MP
SRC := $(wildcard src/*.c src/content/*.c)
OBJ := $(SRC:.c=.o)
DEPS := $(OBJ:.o=.d)
BIN := txtfallout

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

%.o: %.c
	$(CC) $(CFLAGS) $(DEPFLAGS) -c -o $@ $<

test: $(BIN)
	$(CC) $(CFLAGS) -o tests/test_rules tests/test_rules.c $(filter-out src/main.o,$(OBJ))
	./tests/test_rules

clean:
	rm -f $(OBJ) $(DEPS) $(BIN) tests/test_rules

-include $(DEPS)

.PHONY: all test clean
