include ../config.mk

TARGET = nd100-dis
SRCS = nd100-dis.c decode.c iodevs.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(HOST_CC) $(HOST_CFLAGS) -o $@ $(OBJS)

%.o: %.c decode.h iodevs.h
	$(HOST_CC) $(HOST_CFLAGS) -c -o $@ $<

clean:
	rm -f $(TARGET) $(OBJS)

test: $(TARGET)
	cd tests && ./run_tests.sh

.PHONY: all clean test
