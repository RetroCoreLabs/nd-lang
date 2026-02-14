# Makefile for ND100 C runtime library
#
# Assembles csav/cret/crt0 into a.out object files.
# These implement the C calling convention for ND100.

AS = $(HOME)/repos/ragge/norsk_data/nd100-as/as

SRCS = csav.s cret.s crt0.s
OBJS = csav.out cret.out crt0.out

all: $(OBJS)

%.out: %.s
	$(AS) -u -o $@ $<

clean:
	rm -f $(OBJS)

.PHONY: all clean
