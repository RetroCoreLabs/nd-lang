# samples/Makefile for ND-100 libc sample programs

include ../../config.mk

CPP	= $(ND100_CPP)
CC	= $(ND100_CC)
AS	= $(ND100_AS)
LD	= $(ND100_LD)
EMU	= $(ND100_EMU)

CPPFLAGS = -I ../include
CFLAGS	= -xuchar
ASFLAGS	= -u

BUILDDIR = ../build
LIBDIR	= ../lib

# CRT objects needed for linking
CRT_OBJS = \
	$(BUILDDIR)/crt/crt0.o \
	$(BUILDDIR)/crt/csav.o \
	$(BUILDDIR)/crt/cret.o \
	$(BUILDDIR)/crt/__lsh.o \
	$(BUILDDIR)/crt/__rsh.o \
	$(BUILDDIR)/crt/__ursh.o \
	$(BUILDDIR)/crt/cptr_add.o \
	$(BUILDDIR)/crt/cptr_sub.o

SAMPLES = demo

.PHONY: all run clean

all: $(SAMPLES:%=$(BUILDDIR)/%.out)

# Pattern rule: .c -> .out via cpp -> ccom -> as -> ld
$(BUILDDIR)/%.out: %.c
	$(CPP) $(CPPFLAGS) $< $(BUILDDIR)/$*.i
	$(CC) $(CFLAGS) $(BUILDDIR)/$*.i | sed '/^[[:space:]]*\.file/d' > $(BUILDDIR)/$*.s
	$(AS) $(ASFLAGS) -o $(BUILDDIR)/$*.o $(BUILDDIR)/$*.s
	$(LD) -o $@ \
		$(CRT_OBJS) $(BUILDDIR)/$*.o \
		-L $(LIBDIR) -lc
	@echo "Built $@"

run: $(BUILDDIR)/demo.out
	@echo "=== Running demo ==="
	timeout 10 $(EMU) -b aout -i $(BUILDDIR)/demo.out < /dev/null || true
	@echo ""

clean:
	rm -f $(BUILDDIR)/demo.s $(BUILDDIR)/demo.i $(BUILDDIR)/demo.o $(BUILDDIR)/demo.out
