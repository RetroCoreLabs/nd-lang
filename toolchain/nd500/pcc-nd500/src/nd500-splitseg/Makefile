# ND-500 PSEG/DSEG Segment Splitter (nd500-splitseg)
# Splits OMAGIC a.out files into separate instruction and data segments

CC = gcc
CFLAGS = -g -Wall -Wextra -std=c99

TARGET = nd500-splitseg

all: $(TARGET)

$(TARGET): nd500-splitseg.c
	$(CC) $(CFLAGS) $< -o $(TARGET)
	cp $(TARGET) ../../bin/

clean:
	rm -f $(TARGET) ../../bin/nd500-splitseg

.PHONY: all clean
