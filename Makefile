CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS = -Iinclude
SOURCES := $(wildcard src/*.c)
HEADERS := $(wildcard include/*.h)

.PHONY: all test clean
all: ospf_sim

ospf_sim: $(SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) $(LDFLAGS) -o $@

tests/test_lsa: tests/test_lsa.c src/lsa.c $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_lsa.c src/lsa.c $(LDFLAGS) -o $@

test: ospf_sim tests/test_lsa
	./tests/test_lsa
	sh tests/check_round0.sh

clean:
	$(RM) ospf_sim tests/test_lsa
