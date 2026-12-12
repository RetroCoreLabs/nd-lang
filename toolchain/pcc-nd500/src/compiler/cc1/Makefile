#
# PCC Compiler Front-End (Pass 1) Makefile
#

TOOLPREFIX ?= nd500-

VPATH = ../common

CC1OBJ=V_pcc1.o cgram.o xdefs.o scan.o pftn.o trees.o optim.o code.o \
	messages.o mcommon1.o stab.o local.o temp.o common1.o

TARGET=$(TOOLPREFIX)cc1

all: $(TARGET)

$(TARGET): ${CC1OBJ}
	$(CC) $(CFLAGS) $(LDFLAGS) ${CC1OBJ} -o $@
	cp $(TARGET) ../../../bin/

mcommon1.o: ../common/mcommon.c
	$(CC) -c $(CFLAGS) $(IFLAGS) -I../common -DPCC1 ../common/mcommon.c -o mcommon1.o

common1.o: ../common/common.c
	$(CC) -c $(CFLAGS) $(IFLAGS) -I../common -DPCC1 ../common/common.c -o common1.o

messages.o: ../common/messages.c
	$(CC) -c $(CFLAGS) $(IFLAGS) -I../common ../common/messages.c -o messages.o

.c.o:
	$(CC) -c $(CFLAGS) $(IFLAGS) -I../common $*.c

cgram.o: cgram.y
	$(YACC) $(YFLAGS) cgram.y
	mv y.tab.c cgram.c
	$(CC) -c $(CFLAGS) $(IFLAGS) -I../common cgram.c

clean:
	/bin/rm -f $(TARGET) cc1 ${CC1OBJ} y.tab.h cgram.c

