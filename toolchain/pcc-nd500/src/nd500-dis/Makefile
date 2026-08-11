# ND-500 Disassembler (nd500-dis)

CC = gcc
CFLAGS = -g -Wall -I../include
LDFLAGS = -L../lib/aout -L../lib/dom -L../lib/nrf -laout -ldom -lnrf -lcjson

TARGET = nd500-dis
OPCODES_TOOL = ../../bin/nd500-opcodes
INSTRUCTION_TABLE = nd500_instructions.h

all: $(TARGET)

# Generate instruction table from assembler tables
$(INSTRUCTION_TABLE): $(OPCODES_TOOL) ../nd500-as/instrtab.h ../nd500-as/oprndtab.h
	@echo "Generating $(INSTRUCTION_TABLE) from assembler tables..."
	@echo "y" | $(OPCODES_TOOL) -f disasm -o $(INSTRUCTION_TABLE)
	@echo "✓ Generated $(INSTRUCTION_TABLE)"

# Build disassembler (depends on instruction table, color module, libaout, libdom, and libnrf)
$(TARGET): nd500-dis.c nd500_color.c nd500_color.h $(INSTRUCTION_TABLE) ../lib/aout/libaout.a ../lib/dom/libdom.a ../lib/nrf/libnrf.a
	$(CC) $(CFLAGS) nd500-dis.c nd500_color.c -o $(TARGET) $(LDFLAGS)
	cp $(TARGET) ../../bin/

clean:
	rm -f $(TARGET) ../../bin/nd500-dis

# Also provide target to regenerate instruction table manually
regenerate: $(OPCODES_TOOL)
	@echo "y" | $(OPCODES_TOOL) -f disasm -o $(INSTRUCTION_TABLE)
	@echo "✓ Regenerated $(INSTRUCTION_TABLE)"

.PHONY: all clean regenerate

