# Makefile for PCC-ND500 Tools
# Utilities for inspecting and debugging ND-500 binaries

CC = gcc
CFLAGS = -g -Wall -I..

# Tools to build
TOOLS = aoutdump

all: $(TOOLS)

aoutdump: aoutdump.c
	$(CC) $(CFLAGS) $< -o $@
	cp $@ ../bin/

clean:
	rm -f $(TOOLS) ../bin/aoutdump

.PHONY: all clean

