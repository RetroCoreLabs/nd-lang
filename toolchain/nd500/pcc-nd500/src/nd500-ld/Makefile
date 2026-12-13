# Makefile for NDIX-C Linker (ld)
# Original source from NDIX-C (1988)
# Building with gcc for compatibility with old K&R C code

CC = gcc
# The sources are K&R C of the 1980s (implicit int, functions used before they are declared,
# `return;` in a function that returns int). -std=gnu89 says so to the compiler: GCC takes them
# in its default mode with warnings, but clang 16 and newer (Apple clang on macOS) refuse them
# as errors in C99 and later modes. A bare `return;` in an int function is valid C89, but clang
# reports it as an error even in gnu89 mode; -Wno-error=return-type makes it the warning GCC
# gives (and -w hides, as it hides every other warning here).
CFLAGS = -g -w -std=gnu89 -Wno-error=return-type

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

