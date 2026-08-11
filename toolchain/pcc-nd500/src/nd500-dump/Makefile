# ND-500 Object File Inspector (nd500-dump)
# Formerly known as aoutdump

CC = gcc
CFLAGS = -g -Wall -I../include
LDFLAGS = -L../lib/aout -L../lib/nrf -L../lib/desc -laout -lnrf -ldesc

TARGET = nd500-dump

all: $(TARGET)

$(TARGET): nd500-dump.c ../lib/aout/libaout.a ../lib/nrf/libnrf.a ../lib/desc/libdesc.a
	$(CC) $(CFLAGS) nd500-dump.c -o $(TARGET) $(LDFLAGS)
	cp $(TARGET) ../../bin/

clean:
	rm -f $(TARGET) ../../bin/nd500-dump

.PHONY: all clean

