#
# NDIX-C Assembler - Build with PCC
# Created: October 10, 2025
# Source: NDIX-C baseline (commit b279fa9)
# Status: Attempting first build

CC = gcc
# The sources are K&R C of the 1980s (implicit int, functions used before they are declared,
# `return;` in a function that returns int). -std=gnu89 says so to the compiler: GCC takes them
# in its default mode with warnings, but clang 16 and newer (Apple clang on macOS) refuse them
# as errors in C99 and later modes. A bare `return;` in an int function is valid C89, but clang
# reports it as an error even in gnu89 mode; -Wno-error=return-type makes it the warning GCC
# gives (and -w hides, as it hides every other warning here).
CFLAGS = -g -w -I../include -std=gnu89 -Wno-error=return-type

# Sanitizer support (use: make SANITIZE=1)
ifdef SANITIZE
CFLAGS += -fsanitize=address -fsanitize=undefined
LDFLAGS += -fsanitize=address -fsanitize=undefined
endif

# All source files from NDIX-C
SRCS = arithmetic.c as.c asci.c errors.c expr1.c expr2.c \
       filleddata.c globals.c inline.c instrs.c interface.c \
       intfiles.c lex.c lex_compat.c optable.c y.tab.c pass2.c stab.c \
       symtab.c tables.c trace.c utility.c wrap.c xfloat.c \
       xnodelist.c xnodes.c

OBJS = $(SRCS:.c=.o)

TARGET = nd500-as

all: y.tab.c $(TARGET)

# Generate parser from yacc grammar (needed for 64-bit compatibility)
y.tab.c y.tab.h: parse.y
	yacc -d parse.y

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJS) -o $(TARGET)
	cp $(TARGET) ../../bin/

.c.o:
	$(CC) $(CFLAGS) -c $< -o $@

# Don't regenerate lex.c - use pre-generated version (modern flex incompatible)
lex.c: ;

.SUFFIXES: .c .o

clean:
	rm -f $(TARGET) $(OBJS) ../../bin/nd500-as
	rm -f BUILD_LOG*.txt ERROR_ANALYSIS.md

.PHONY: all clean

