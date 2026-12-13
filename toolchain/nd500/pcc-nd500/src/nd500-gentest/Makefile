# Makefile for nd500-gentest
# Generates comprehensive assembly test files from instruction JSON

CC = gcc
CFLAGS = -Wall -O2 -std=c99
BINDIR = ../../bin

TARGET = nd500-gentest
SRCS = nd500-gentest.c
OBJS = $(SRCS:.c=.o)

.PHONY: all clean install

all: $(TARGET) install

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $<

install: $(TARGET)
	@mkdir -p $(BINDIR)
	@cp $(TARGET) $(BINDIR)/
	@chmod 755 $(BINDIR)/$(TARGET)

clean:
	rm -f $(TARGET) $(OBJS)
