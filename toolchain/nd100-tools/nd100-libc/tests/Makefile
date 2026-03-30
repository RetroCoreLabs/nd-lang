# tests/Makefile for ND-100 libc tests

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
	$(BUILDDIR)/crt/crt0_helper.o \
	$(BUILDDIR)/crt/csav.o \
	$(BUILDDIR)/crt/cret.o \
	$(BUILDDIR)/crt/__lsh.o \
	$(BUILDDIR)/crt/__rsh.o \
	$(BUILDDIR)/crt/__ursh.o \
	$(BUILDDIR)/crt/cptr_add.o \
	$(BUILDDIR)/crt/cptr_sub.o

TESTS = test_hello test_string test_printf test_ctype test_fputs \
	test_sbyt test_sprintf test_strn

.PHONY: all test test-splitid test-both clean $(TESTS)

all: $(TESTS)

test: $(TESTS)
	@echo ""
	@echo "All tests completed (0407 mode)."

test-splitid:
	@echo "=== Split I/D (0411) tests ==="
	./run_tests.sh -I

test-both:
	@echo "=== All tests: 0407 + 0411 ==="
	./run_tests.sh -i

# Pattern rule: build and run any test_* target (0407 mode)
$(TESTS): %: %.c
	$(CPP) $(CPPFLAGS) $< $(BUILDDIR)/$*.i
	$(CC) $(CFLAGS) $(BUILDDIR)/$*.i | sed '/^[[:space:]]*\.file/d' > $(BUILDDIR)/$*.s
	$(AS) $(ASFLAGS) -o $(BUILDDIR)/$*.o $(BUILDDIR)/$*.s
	$(LD) -o $(BUILDDIR)/$*.out \
		$(CRT_OBJS) $(BUILDDIR)/$*.o \
		-L $(LIBDIR) -lc
	@echo "=== Running $* ==="
	timeout 10 $(EMU) -b aout -i $(BUILDDIR)/$*.out < /dev/null || true
	@echo ""

clean:
	rm -f $(BUILDDIR)/test_*.s $(BUILDDIR)/test_*.i $(BUILDDIR)/test_*.o
	rm -f $(BUILDDIR)/test_*.out $(BUILDDIR)/test_*_splitid.out
