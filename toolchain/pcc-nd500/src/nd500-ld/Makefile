# Makefile for NDIX-C Linker (ld)
# Original source from NDIX-C (1988)
# Building with gcc for compatibility with old K&R C code

CC = gcc
CFLAGS = -g -w

# Sanitizer support (use: make SANITIZE=1)
ifdef SANITIZE
CFLAGS += -fsanitize=address -fsanitize=undefined
LDFLAGS += -fsanitize=address -fsanitize=undefined
endif

# Disable PIE for old code compatibility
LDFLAGS += -no-pie

# Linker is a single source file
SRCS = ld.c
OBJS = $(SRCS:.c=.o)
TARGET = nd500-ld

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJS) -o $(TARGET)
	cp $(TARGET) ../../bin/

.c.o:
	$(CC) $(CFLAGS) -c $< -o $@

.SUFFIXES: .c .o

clean:
	rm -f $(TARGET) $(OBJS) ../../bin/nd500-ld
	rm -f BUILD_LOG*.txt ERROR_ANALYSIS.md FIX_TRACKING.md

.PHONY: all clean

