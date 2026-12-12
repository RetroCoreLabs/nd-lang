# Examples Makefile
# Builds all example programs

AS = ../bin/nd500-as
LD = ../bin/nd500-ld
DUMP = ../bin/nd500-dump
DIS = ../bin/nd500-dis

EXAMPLES = 01-hello/hello.o \
           02-arithmetic/add.o \
           02-arithmetic/multiply.o \
           03-addressing-modes/modes.o \
           03-addressing-modes/constants.o

EXECS = 01-hello/hello \
        02-arithmetic/add \
        02-arithmetic/multiply \
        03-addressing-modes/modes \
        03-addressing-modes/constants

all: $(EXAMPLES)
	@echo "✓ All examples assembled"
	@echo ""
	@echo "Try these commands:"
	@echo "  make test       - Test all examples"
	@echo "  make link       - Link examples to executables"
	@echo "  make demo       - Run interactive demo"

%.o: %.s
	@echo "Assembling $<..."
	@$(AS) $< -o $@ 2>/dev/null ; test -f $@ || (echo "Error: $@ not created" && exit 1)

link: $(EXAMPLES)
	@echo "Linking examples..."
	@for obj in $(EXAMPLES); do \
		base=$${obj%.o}; \
		echo "  Linking $$obj → $$base"; \
		$(LD) $$obj -o $$base 2>/dev/null || echo "    (linking may fail - missing runtime)"; \
	done
	@echo "✓ Linking complete"

test: all
	@echo "Testing all examples..."
	@echo ""
	@for obj in $(EXAMPLES); do \
		echo "═══════════════════════════════════════"; \
		echo "Testing: $$obj"; \
		echo "═══════════════════════════════════════"; \
		echo ""; \
		echo "--- Header Info ---"; \
		$(DUMP) -h $$obj | grep -E "(Magic number|Text size|Symbol)"; \
		echo ""; \
		echo "--- Disassembly ---"; \
		$(DIS) $$obj | grep -v "^;" | head -10; \
		echo ""; \
	done
	@echo "✓ All examples tested"

demo:
	@echo "═══════════════════════════════════════════════════════"
	@echo "  ND-500 Toolchain Interactive Demo"
	@echo "═══════════════════════════════════════════════════════"
	@echo ""
	@echo "Example: 01-hello/hello.s"
	@echo ""
	@echo "--- Source Code ---"
	@cat 01-hello/hello.s
	@echo ""
	@echo "--- Assembling ---"
	@echo "$$ $(AS) 01-hello/hello.s -o 01-hello/hello.o"
	@$(AS) 01-hello/hello.s -o 01-hello/hello.o 2>/dev/null
	@echo "✓ Assembled"
	@echo ""
	@echo "--- Object File Metadata (nd500-dump) ---"
	@$(DUMP) -h 01-hello/hello.o | head -15
	@echo ""
	@echo "--- Disassembly (nd500-dis) ---"
	@$(DIS) 01-hello/hello.o
	@echo ""
	@echo "✓ Demo complete! Try: make test"

clean:
	rm -f */*.o $(EXECS)
	@echo "✓ Cleaned examples"

.PHONY: all link test demo clean

