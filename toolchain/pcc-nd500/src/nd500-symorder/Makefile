# ND-500 Symbol Table Reordering Tool (nd500-symorder)
# Reorders symbol tables in a.out executables for optimized debugger/profiler performance

CC = gcc
CFLAGS = -g -Wall -Wextra -std=c99 -I../include

TARGET = nd500-symorder

all: $(TARGET)

$(TARGET): nd500-symorder.c
	$(CC) $(CFLAGS) $< -o $(TARGET)
	cp $(TARGET) ../../bin/

clean:
	rm -f $(TARGET) ../../bin/nd500-symorder

.PHONY: all clean
