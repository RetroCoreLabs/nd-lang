# Makefile for ND100 C runtime library
#
# Assembles csav/cret/crt0 into a.out object files.
# These implement the C calling convention for ND100.

AS = $(HOME)/repos/norsk_data/nd100-as/nd100-as

SRCS = csav.s cret.s crt0.s __lsh.s __rsh.s __ursh.s cptr_add.s cptr_sub.s cptr_norm.s __lmul.s
OBJS = csav.out cret.out crt0.out __lsh.out __rsh.out __ursh.out cptr_add.out cptr_sub.out cptr_norm.out __lmul.out

all: $(OBJS)

%.out: %.s
	$(AS) -u -o $@ $<

clean:
	rm -f $(OBJS)

.PHONY: all clean
