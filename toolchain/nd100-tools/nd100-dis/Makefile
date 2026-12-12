include ../config.mk

TARGET = nd100-dis
SRCS = nd100-dis.c decode.c iodevs.c moncalls.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

# iodevs.c is generated from the canonical io-devices.json spec.
iodevs.c: io-devices.json gen_iodevs.py
	python3 gen_iodevs.py io-devices.json > $@

$(TARGET): $(OBJS)
	$(HOST_CC) $(HOST_CFLAGS) -o $@ $(OBJS)

%.o: %.c decode.h iodevs.h moncalls.h
	$(HOST_CC) $(HOST_CFLAGS) -c -o $@ $<

clean:
	rm -f $(TARGET) $(OBJS)

test: $(TARGET)
	cd tests && ./run_tests.sh

install: $(TARGET)
	install -d $(DESTDIR)$(PREFIX)/bin
	install -m 755 $(TARGET) $(DESTDIR)$(PREFIX)/bin/

.PHONY: all clean test install
