#
# PCC Compiler Master Makefile
#
TARGET = ND500

# Configuration (from top-level or defaults)
TOOLPREFIX ?= nd500-

# Shared flags
IFLAGS =
WFLAGS=-Wno-extra-tokens -Wno-implicit-int -Wno-deprecated-non-prototype \
	-Wno-comment -Wno-tautological-pointer-compare \
	-Wno-incompatible-function-pointer-types -Wno-return-type \
	-Wno-parentheses -Wno-incompatible-library-redeclaration \
	-Wno-empty-body -Wno-int-conversion -Wno-string-plus-int \
	-Wno-array-bounds -Wno-format-security -Wno-shift-negative-value
CFLAGS = -g -DVAX_UNIX -DDBX -UREPORT -D$(TARGET) ${WFLAGS} -Dnd500
YFLAGS=-d

# Don't export BINDIR - let driver Makefile set compiler pass locations
export CFLAGS IFLAGS YFLAGS TARGET WFLAGS TOOLPREFIX

.PHONY: all clean cc1 cc2 driver preprocessor

all: driver preprocessor cc1 cc2

driver:
	$(MAKE) -C driver

preprocessor:
	$(MAKE) -C preprocessor

cc1:
	$(MAKE) -C cc1

cc2:
	$(MAKE) -C cc2

clean:
	$(MAKE) -C driver clean
	$(MAKE) -C preprocessor clean
	$(MAKE) -C cc1 clean
	$(MAKE) -C cc2 clean
	rm -f *.o

