#
# NDIX-C Assembler - Build with PCC
# Created: October 10, 2025
# Source: NDIX-C baseline (commit b279fa9)
# Status: Attempting first build

CC = gcc
CFLAGS = -g -w

# Sanitizer support (use: make SANITIZE=1)
ifdef SANITIZE
CFLAGS += -fsanitize=address -fsanitize=undefined
LDFLAGS += -fsanitize=address -fsanitize=undefined
endif

# All source files from NDIX-C
SRCS = arithmetic.c as.c asci.c errors.c expr1.c expr2.c \
       filleddata.c globals.c inline.c instrs.c interface.c \
       intfiles.c lex.c lex_compat.c optable.c parse.c pass2.c stab.c \
       symtab.c tables.c trace.c utility.c wrap.c xfloat.c \
       xnodelist.c xnodes.c

OBJS = $(SRCS:.c=.o)

TARGET = nd500-as

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJS) -o $(TARGET) -ll
	cp $(TARGET) ../../bin/

.c.o:
	$(CC) $(CFLAGS) -c $< -o $@

# Don't regenerate lex.c or parse.c - use pre-generated versions
lex.c parse.c: ;

.SUFFIXES: .c .o

clean:
	rm -f $(TARGET) $(OBJS) ../../bin/nd500-as
	rm -f BUILD_LOG*.txt ERROR_ANALYSIS.md

.PHONY: all clean

