#
# NDIX-C Assembler - Build with PCC
# Created: October 10, 2025
# Source: NDIX-C baseline (commit b279fa9)
# Status: Attempting first build

CC = gcc
CFLAGS = -g -w -I../include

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

