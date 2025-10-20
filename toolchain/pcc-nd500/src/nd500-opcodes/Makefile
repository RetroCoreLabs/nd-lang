# ND-500 Instruction Metadata Extractor (nd500-opcodes)

CC = gcc
CFLAGS = -g -Wall -I../nd500-as -I../include

TARGET = nd500-opcodes
SRCS = nd500-opcodes.c ../nd500-as/tables.c
OBJS = nd500-opcodes.o tables.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET)
	cp $(TARGET) ../../bin/

nd500-opcodes.o: nd500-opcodes.c
	$(CC) $(CFLAGS) -c nd500-opcodes.c -o nd500-opcodes.o

tables.o: ../nd500-as/tables.c
	$(CC) $(CFLAGS) -c ../nd500-as/tables.c -o tables.o

clean:
	rm -f $(TARGET) $(OBJS) ../../bin/$(TARGET)

.PHONY: all clean

