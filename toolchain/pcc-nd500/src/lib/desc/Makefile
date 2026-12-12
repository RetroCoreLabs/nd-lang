# Makefile for libdesc - ND-500 DESCRIPTION-FILE:DESC utilities
# Library for reading the old ND-500(0) domain format's per-user index file

CC = gcc
AR = ar
CFLAGS = -g -Wall -Wextra -I../../include
ARFLAGS = rcs

LIB = libdesc.a
OBJS = desc_utils.o

TEST_BIN = desc_test
TEST_SRC = desc_test.c
DESC_SAMPLE = <drive-e>/Dev/Ronny/ND500UC/Floppy/210319H02-XX-01D/description-file.desc

.PHONY: all clean test

all: $(LIB)

$(LIB): $(OBJS)
	$(AR) $(ARFLAGS) $@ $^

desc_utils.o: desc_utils.c ../../include/desc_utils.h ../../include/nd500/desc.h
	$(CC) $(CFLAGS) -c desc_utils.c -o $@

$(TEST_BIN): $(TEST_SRC) $(LIB)
	$(CC) $(CFLAGS) $(TEST_SRC) -o $(TEST_BIN) -L. -ldesc

# Build and run the standalone sanity-check demo against the real H02 installer floppy sample.
test: $(TEST_BIN)
	./$(TEST_BIN) $(DESC_SAMPLE)

clean:
	rm -f $(LIB) $(OBJS) $(TEST_BIN)
