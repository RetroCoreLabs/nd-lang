include ../config.mk

TARGET = nd100-dump

all: $(TARGET)

$(TARGET): nd100-dump.c
	$(HOST_CC) $(HOST_CFLAGS) -o $@ $<

clean:
	rm -f $(TARGET)

.PHONY: all clean
