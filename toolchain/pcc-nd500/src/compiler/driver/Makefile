#
# PCC Compiler Driver Makefile
#

CCOBJ=V_pcc.o cc.o

all: cc

cc: ${CCOBJ}
	$(CC) $(CFLAGS) $(LDFLAGS) ${CCOBJ} -o $@
	cp cc ../../../bin/

.c.o:
	$(CC) -c $(CFLAGS) $(IFLAGS) -I../common $*.c

clean:
	/bin/rm -f cc ${CCOBJ}

