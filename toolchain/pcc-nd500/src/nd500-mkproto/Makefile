# ND-500 FFS image populator (nd500-mkproto)
# Modern C port of NDIX mkproto.c - reads/writes 32-bit big-endian on-disk format

CC = gcc
CFLAGS = -g -O2 -Wall -Wextra -std=c99

TARGET = nd500-mkproto

all: $(TARGET)

$(TARGET): nd500-mkproto.c
	$(CC) $(CFLAGS) $< -o $(TARGET)
	cp $(TARGET) ../../bin/

clean:
	rm -f $(TARGET) ../../bin/nd500-mkproto

.PHONY: all clean
