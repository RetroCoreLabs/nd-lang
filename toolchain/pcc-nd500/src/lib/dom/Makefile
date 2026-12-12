# Makefile for libdom - ND-500 DOM/SEG file utilities
# Library for reading and parsing Domain and Segment files

CC = gcc
AR = ar
CFLAGS = -g -Wall -Wextra -I../../include
ARFLAGS = rcs

LIB = libdom.a
OBJS = dom_utils.o

.PHONY: all clean

all: $(LIB)

$(LIB): $(OBJS)
	$(AR) $(ARFLAGS) $@ $^

dom_utils.o: dom_utils.c ../../include/dom_utils.h ../../include/nd500/dom.h
	$(CC) $(CFLAGS) -c dom_utils.c -o $@

clean:
	rm -f $(LIB) $(OBJS)
