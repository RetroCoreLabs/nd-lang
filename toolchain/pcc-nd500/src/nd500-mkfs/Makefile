# ND-500 FFS image creator (nd500-mkfs)
# Modern C port of NDIX mkfs.c - emits 32-bit big-endian on-disk format

CC = gcc
CFLAGS = -g -O2 -Wall -Wextra -std=c99

TARGET = nd500-mkfs

all: $(TARGET)

$(TARGET): nd500-mkfs.c
	$(CC) $(CFLAGS) $< -o $(TARGET)
	cp $(TARGET) ../../bin/

clean:
	rm -f $(TARGET) ../../bin/nd500-mkfs

.PHONY: all clean
