# Makefile for libaout - ND-500 a.out file utilities
# Shared library for nd500-dump, nd500-dis, and other tools

CC = gcc
AR = ar
CFLAGS = -g -Wall -Wextra -I../../include
ARFLAGS = rcs

LIB = libaout.a
OBJS = aout_utils.o

.PHONY: all clean

all: $(LIB)

$(LIB): $(OBJS)
	$(AR) $(ARFLAGS) $@ $^

aout_utils.o: aout_utils.c ../../include/aout_utils.h ../../include/nd500/a.out.h
	$(CC) $(CFLAGS) -c aout_utils.c -o $@

clean:
	rm -f $(LIB) $(OBJS)
