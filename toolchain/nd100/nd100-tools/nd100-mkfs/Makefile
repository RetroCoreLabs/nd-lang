include ../config.mk

LIBC_DIR = $(HOME)/repos/nd100-tools/nd100-libc

.PHONY: all test clean

all: mkboot build/boot.out

# --- Host tool ---

mkboot: src/mkboot.c
	$(HOST_CC) $(HOST_CFLAGS) -o $@ $<

# --- Boot block ---

build/boot.out: build/boot.o
	$(ND100_LD) -o $@ $<

build/boot.o: boot/boot.s | build
	$(ND100_AS) -u -o $@ $<

build:
	mkdir -p build

# --- Test: build payload, create image, run on emulator ---

test: all
	$(MAKE) -C $(LIBC_DIR)
	# Compile test payload
	$(ND100_CPP) -I $(LIBC_DIR)/include tests/test_hello.c build/test.i
	$(ND100_CC) -xuchar build/test.i | sed '/^[[:space:]]*\.file/d' > build/test.s
	$(ND100_AS) -u -o build/test.o build/test.s
	$(ND100_LD) -T 04000 -o build/test.out \
		$(LIBC_DIR)/build/crt/crt0.o \
		$(LIBC_DIR)/build/crt/csav.o $(LIBC_DIR)/build/crt/cret.o \
		$(LIBC_DIR)/build/crt/__lsh.o $(LIBC_DIR)/build/crt/__rsh.o \
		$(LIBC_DIR)/build/crt/__ursh.o \
		$(LIBC_DIR)/build/crt/cptr_add.o $(LIBC_DIR)/build/crt/cptr_sub.o \
		build/test.o -L $(LIBC_DIR)/lib -lc
	# Create bootable SMD image
	./mkboot -o build/test.img build/boot.out build/test.out
	# Inspect artifacts
	$(ND100_DUMP) -s build/boot.out
	$(ND100_DUMP) -h build/test.out
	# Run on emulator (timeout after 5 seconds)
	timeout 5 $(ND100_EMU) -b smd -i build/test.img || true

clean:
	rm -rf build mkboot
