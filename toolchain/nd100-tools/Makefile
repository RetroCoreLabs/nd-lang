include config.mk

SUBDIRS = nd100-ld nd100-dump nd100-dis nd100-libc

.PHONY: all nd100-ld nd100-dump nd100-dis nd100-libc test sample clean install

all: nd100-ld nd100-dump nd100-dis nd100-libc

# Host tools can build in parallel
nd100-ld nd100-dump nd100-dis:
	$(MAKE) -C $@

# nd100-libc depends on the linker
nd100-libc: nd100-ld
	$(MAKE) -C nd100-libc

sample: nd100-libc
	$(MAKE) -C nd100-libc/samples run

test: all
	$(MAKE) -C nd100-ld test
	$(MAKE) -C nd100-dis test
	$(MAKE) -C nd100-libc test

install: all
	$(MAKE) -C nd100-ld install PREFIX=$(PREFIX) DESTDIR=$(DESTDIR)
	$(MAKE) -C nd100-dump install PREFIX=$(PREFIX) DESTDIR=$(DESTDIR)
	$(MAKE) -C nd100-dis install PREFIX=$(PREFIX) DESTDIR=$(DESTDIR)
	$(MAKE) -C nd100-libc install PREFIX=$(PREFIX) DESTDIR=$(DESTDIR)

clean:
	for dir in $(SUBDIRS); do $(MAKE) -C $$dir clean; done
