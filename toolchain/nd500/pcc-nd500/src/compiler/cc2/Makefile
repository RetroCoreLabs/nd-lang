#
# PCC Compiler Back-End (Pass 2) Makefile
#

TOOLPREFIX ?= nd500-

CC2OBJ=V_pcc2.o reader.o match.o allo.o mcommon2.o rdic.o local2.o \
	order.o table.o common2.o

TARGET=$(TOOLPREFIX)cc2

all: $(TARGET)

$(TARGET): ${CC2OBJ}
	$(CC) $(CFLAGS) $(LDFLAGS) ${CC2OBJ} -o $@
	cp $(TARGET) ../../../bin/

mcommon2.o: ../common/mcommon.c
	$(CC) -c $(CFLAGS) $(IFLAGS) -I../common -DPCC2 ../common/mcommon.c -o mcommon2.o

common2.o: ../common/common.c
	$(CC) -c $(CFLAGS) $(IFLAGS) -I../common -DPCC2 ../common/common.c -o common2.o

.c.o:
	$(CC) -c $(CFLAGS) $(IFLAGS) -I../common $*.c

clean:
	/bin/rm -f $(TARGET) cc2 ${CC2OBJ}

