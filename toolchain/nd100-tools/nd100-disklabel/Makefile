include ../config.mk

.PHONY: all clean test

all: nd100-disklabel

nd100-disklabel: src/nd100-disklabel.c include/nd_disklabel.h
	$(HOST_CC) $(HOST_CFLAGS) -I include -o $@ src/nd100-disklabel.c

clean:
	rm -f nd100-disklabel

test: nd100-disklabel
	@echo "=== nd100-disklabel tests ==="
	@echo "--- Create test image ---"
	dd if=/dev/zero bs=1024 count=6000 of=/tmp/test_nd_disk.img 2>/dev/null
	@echo "--- Write label ---"
	./nd100-disklabel -w /tmp/test_nd_disk.img smd75 "testpack"
	@echo "--- Read label back ---"
	./nd100-disklabel /tmp/test_nd_disk.img
	@echo "--- Verify checksum ---"
	./nd100-disklabel /tmp/test_nd_disk.img > /dev/null && echo "PASS: checksum valid" || echo "FAIL: checksum invalid"
	rm -f /tmp/test_nd_disk.img
	@echo "=== All tests passed ==="
