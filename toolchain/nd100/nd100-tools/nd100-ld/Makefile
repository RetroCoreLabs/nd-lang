include ../config.mk

# Makefile for nd100-ld - ND-100 Linker

CC = $(HOST_CC)
CFLAGS = $(HOST_CFLAGS)
LDFLAGS =

SRCDIR = src
OBJDIR = build

SRCS = $(SRCDIR)/nd100-ld.c \
       $(SRCDIR)/aout16.c \
       $(SRCDIR)/symbol.c \
       $(SRCDIR)/reloc.c \
       $(SRCDIR)/archive.c \
       $(SRCDIR)/map.c \
       $(SRCDIR)/util.c

OBJS = $(patsubst $(SRCDIR)/%.c,$(OBJDIR)/%.o,$(SRCS))

TARGET = nd100-ld

.PHONY: all clean install test

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $(OBJS)

$(OBJDIR)/%.o: $(SRCDIR)/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -I$(SRCDIR) -c -o $@ $<

$(OBJDIR):
	mkdir -p $(OBJDIR)

clean:
	rm -rf $(OBJDIR) $(TARGET)

test: $(TARGET)
	cd tests && ./run_tests.sh

install: $(TARGET)
	install -d $(DESTDIR)$(PREFIX)/bin
	install -m 755 $(TARGET) $(DESTDIR)$(PREFIX)/bin/

# Dependencies (auto-generated would be better, but these suffice)
$(OBJDIR)/nd100-ld.o: $(SRCDIR)/nd100-ld.c $(SRCDIR)/aout16.h \
    $(SRCDIR)/symbol.h $(SRCDIR)/reloc.h $(SRCDIR)/archive.h $(SRCDIR)/util.h
$(OBJDIR)/aout16.o: $(SRCDIR)/aout16.c $(SRCDIR)/aout16.h $(SRCDIR)/util.h
$(OBJDIR)/symbol.o: $(SRCDIR)/symbol.c $(SRCDIR)/symbol.h $(SRCDIR)/aout16.h \
    $(SRCDIR)/util.h
$(OBJDIR)/reloc.o: $(SRCDIR)/reloc.c $(SRCDIR)/reloc.h $(SRCDIR)/aout16.h \
    $(SRCDIR)/symbol.h $(SRCDIR)/util.h
$(OBJDIR)/archive.o: $(SRCDIR)/archive.c $(SRCDIR)/archive.h $(SRCDIR)/aout16.h \
    $(SRCDIR)/symbol.h $(SRCDIR)/util.h
$(OBJDIR)/map.o: $(SRCDIR)/map.c $(SRCDIR)/aout16.h $(SRCDIR)/symbol.h \
    $(SRCDIR)/util.h
$(OBJDIR)/util.o: $(SRCDIR)/util.c $(SRCDIR)/util.h
