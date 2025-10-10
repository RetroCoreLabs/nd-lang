#
# PCC-ND500 Master Source Makefile
#

.PHONY: all clean compiler linker

all: compiler linker

compiler:
	$(MAKE) -C compiler

linker:
	@echo "Linker source will be implemented here"
	@echo "Creating placeholder linker directory structure..."

clean:
	$(MAKE) -C compiler clean
	@if [ -f linker/Makefile ]; then $(MAKE) -C linker clean; fi
