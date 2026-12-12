include ../config.mk

TARGET = nd100-dump

all: $(TARGET)

$(TARGET): nd100-dump.c
	$(HOST_CC) $(HOST_CFLAGS) -o $@ $<

clean:
	rm -f $(TARGET)

install: $(TARGET)
	install -d $(DESTDIR)$(PREFIX)/bin
	install -m 755 $(TARGET) $(DESTDIR)$(PREFIX)/bin/

.PHONY: all clean install
