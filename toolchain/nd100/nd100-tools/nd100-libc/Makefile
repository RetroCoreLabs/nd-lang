include ../config.mk

# Makefile for ND-100 libc
#
# Build pipeline:
#   1. Hand-optimized .s files -> as -> .o objects (assembly functions)
#   2. C files -> cpp -> ccom -> as -> .o objects (complex functions)
#   3. .o objects -> ar -> libc.a archive

CPP	= $(ND100_CPP)
CC	= $(ND100_CC)
AS	= $(ND100_AS)
AR	= ar
LD	= $(ND100_LD)
EMU	= $(ND100_EMU)

CPPFLAGS = -I include
CFLAGS	= -xuchar
ASFLAGS	= -u -ag

BUILDDIR = build
LIBDIR	= lib

# CRT assembly sources (assembled only, not archived)
CRT_SRCS = \
	src/crt/crt0.s \
	src/crt/crt0_splitid.s \
	src/crt/csav.s \
	src/crt/cret.s \
	src/crt/__lsh.s \
	src/crt/__rsh.s \
	src/crt/__ursh.s \
	src/crt/cptr_add.s \
	src/crt/cptr_sub.s

# CRT C sources (compiled by PCC, get csav prologue for split I/D)
CRT_C_SRCS = \
	src/crt/crt0_helper.c

# Hand-optimized assembly library sources
LIB_ASM_SRCS = \
	src/stdio/putchar.s \
	src/stdio/getchar.s \
	src/stdio/puts.s \
	src/string/strlen.s \
	src/string/strcpy.s \
	src/string/strcmp.s \
	src/string/strcat.s \
	src/string/strchr.s \
	src/string/memcpy.s \
	src/string/memset.s \
	src/string/memcmp.s \
	src/string/memmove.s \
	src/stdlib/abs.s \
	src/stdlib/exit.s \
	src/stdlib/div.s \
	src/stdlib/rand.s \
	src/ctype/toupper.s

# C library sources (complex logic, kept in C)
LIB_C_SRCS = \
	src/stdio/printf.c \
	src/stdio/sprintf.c \
	src/stdio/fputs.c \
	src/stdio/fgets.c \
	src/stdlib/atoi.c \
	src/stdlib/itoa.c \
	src/stdlib/malloc.c \
	src/ctype/ctype.c \
	src/assert/assert.c

# Derive object file paths
CRT_OBJS = $(CRT_SRCS:src/%.s=$(BUILDDIR)/%.o) $(CRT_C_SRCS:src/%.c=$(BUILDDIR)/%.o)
LIB_ASM_OBJS = $(LIB_ASM_SRCS:src/%.s=$(BUILDDIR)/%.o)
LIB_C_OBJS = $(LIB_C_SRCS:src/%.c=$(BUILDDIR)/%.o)
LIB_OBJS = $(LIB_ASM_OBJS) $(LIB_C_OBJS)

.PHONY: all clean test dirs install

all: dirs $(CRT_OBJS) $(LIBDIR)/libc.a

dirs:
	@mkdir -p $(BUILDDIR)/crt
	@mkdir -p $(BUILDDIR)/stdio
	@mkdir -p $(BUILDDIR)/string
	@mkdir -p $(BUILDDIR)/stdlib
	@mkdir -p $(BUILDDIR)/ctype
	@mkdir -p $(BUILDDIR)/assert
	@mkdir -p $(LIBDIR)

# Archive library objects
$(LIBDIR)/libc.a: $(LIB_OBJS)
	$(AR) rcS $@ $(LIB_OBJS)
	@echo "Built $@"

# Compile C source: preprocess -> compile (stdout, strip .file) -> assemble
$(BUILDDIR)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CPP) $(CPPFLAGS) $< $(BUILDDIR)/$*.i
	$(CC) $(CFLAGS) $(BUILDDIR)/$*.i | sed '/^[[:space:]]*\.file/d' > $(BUILDDIR)/$*.s
	$(AS) $(ASFLAGS) -o $@ $(BUILDDIR)/$*.s

# Assemble .s files directly (CRT and hand-optimized library sources)
$(BUILDDIR)/%.o: src/%.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

clean:
	rm -rf $(BUILDDIR) $(LIBDIR)

install: all
	install -d $(DESTDIR)$(PREFIX)/lib/nd100
	install -d $(DESTDIR)$(PREFIX)/include/nd100
	install -m 644 $(LIBDIR)/libc.a $(DESTDIR)$(PREFIX)/lib/nd100/
	for f in $(CRT_OBJS); do install -m 644 $$f $(DESTDIR)$(PREFIX)/lib/nd100/; done
	cp -r include/* $(DESTDIR)$(PREFIX)/include/nd100/

# CRT objects for linking (shared by run, run-sample, tests)
# Use SPLITID=1 for split I/D (0411) mode.
LINK_CRT_COMMON = \
	$(BUILDDIR)/crt/crt0_helper.o \
	$(BUILDDIR)/crt/csav.o \
	$(BUILDDIR)/crt/cret.o \
	$(BUILDDIR)/crt/__lsh.o \
	$(BUILDDIR)/crt/__rsh.o \
	$(BUILDDIR)/crt/__ursh.o \
	$(BUILDDIR)/crt/cptr_add.o \
	$(BUILDDIR)/crt/cptr_sub.o

ifdef SPLITID
LINK_CRT = $(BUILDDIR)/crt/crt0_splitid.o $(LINK_CRT_COMMON)
LDFLAGS_MODE = -i
else
LINK_CRT = $(BUILDDIR)/crt/crt0.o $(LINK_CRT_COMMON)
LDFLAGS_MODE =
endif

# Test targets
test: all
	@$(MAKE) -C tests test

# Build and run a single test: make run TEST=tests/test_hello
# Add SPLITID=1 for split I/D: make run TEST=tests/test_hello SPLITID=1
run: all
	@if [ -z "$(TEST)" ]; then echo "Usage: make run TEST=tests/test_hello"; exit 1; fi
	@rm -f $(BUILDDIR)/test_tmp.i $(BUILDDIR)/test_tmp.s $(BUILDDIR)/test_tmp.o
	$(CPP) $(CPPFLAGS) $(TEST).c $(BUILDDIR)/test_tmp.i
	$(CC) $(CFLAGS) $(BUILDDIR)/test_tmp.i | sed '/^[[:space:]]*\.file/d' > $(BUILDDIR)/test_tmp.s
	$(AS) $(ASFLAGS) -o $(BUILDDIR)/test_tmp.o $(BUILDDIR)/test_tmp.s
	$(LD) $(LDFLAGS_MODE) -m -o $(BUILDDIR)/test_tmp.out \
		$(LINK_CRT) \
		$(BUILDDIR)/test_tmp.o \
		-L $(LIBDIR) -lc
	timeout 10 $(EMU) -b aout -i $(BUILDDIR)/test_tmp.out

# Build and run a sample: make run-sample SAMPLE=samples/demo
# Add SPLITID=1 for split I/D: make run-sample SAMPLE=samples/demo SPLITID=1
run-sample: all
	@if [ -z "$(SAMPLE)" ]; then echo "Usage: make run-sample SAMPLE=samples/demo"; exit 1; fi
	@rm -f $(BUILDDIR)/sample_tmp.i $(BUILDDIR)/sample_tmp.s $(BUILDDIR)/sample_tmp.o
	$(CPP) $(CPPFLAGS) $(SAMPLE).c $(BUILDDIR)/sample_tmp.i
	$(CC) $(CFLAGS) $(BUILDDIR)/sample_tmp.i | sed '/^[[:space:]]*\.file/d' > $(BUILDDIR)/sample_tmp.s
	$(AS) $(ASFLAGS) -o $(BUILDDIR)/sample_tmp.o $(BUILDDIR)/sample_tmp.s
	$(LD) $(LDFLAGS_MODE) -m -o $(BUILDDIR)/sample_tmp.out \
		$(LINK_CRT) \
		$(BUILDDIR)/sample_tmp.o \
		-L $(LIBDIR) -lc
	timeout 15 $(EMU) -b aout -i $(BUILDDIR)/sample_tmp.out
