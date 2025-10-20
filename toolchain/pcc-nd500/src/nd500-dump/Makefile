# ND-500 Object File Inspector (nd500-dump)
# Formerly known as aoutdump

CC = gcc
CFLAGS = -g -Wall -I../include
LDFLAGS = -L../lib/aout -laout

TARGET = nd500-dump

all: $(TARGET)

$(TARGET): nd500-dump.c ../lib/aout/libaout.a
	$(CC) $(CFLAGS) nd500-dump.c -o $(TARGET) $(LDFLAGS)
	cp $(TARGET) ../../bin/

clean:
	rm -f $(TARGET) ../../bin/nd500-dump

.PHONY: all clean

