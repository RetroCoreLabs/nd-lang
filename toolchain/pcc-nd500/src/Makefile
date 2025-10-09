#
# 
#
TARGET = ND500
#
IFLAGS =
WFLAGS=-Wno-extra-tokens -Wno-implicit-int -Wno-deprecated-non-prototype \
	-Wno-comment -Wno-tautological-pointer-compare \
	-Wno-incompatible-function-pointer-types -Wno-return-type \
	-Wno-parentheses -Wno-incompatible-library-redeclaration \
	-Wno-empty-body -Wno-int-conversion -Wno-string-plus-int \
	-Wno-array-bounds -Wno-format-security -Wno-shift-negative-value
CFLAGS = -g -DVAX_UNIX -DDBX -UREPORT -D$(TARGET) ${WFLAGS} -Dnd500
YFLAGS=-d

CCOBJ=V_pcc.o cc.o
CPPOBJ=cpp.o cpy.o yylex.o
CC1OBJ=V_pcc1.o cgram.o xdefs.o scan.o pftn.o trees.o optim.o code.o \
	messages.o mcommon1.o stab.o local.o temp.o common1.o
CC2OBJ=V_pcc2.o reader.o match.o allo.o mcommon2.o rdic.o local2.o \
	order.o table.o common2.o

all:	cc cpp cc1 cc2


cc:	${CCOBJ}
	$(CC) $(CFLAGS) $(LDFLAGS) ${CCOBJ} -o $@

cpp:	${CPPOBJ}
	$(CC) $(CFLAGS) $(LDFLAGS) ${CPPOBJ} -o $@

cc1:	${CC1OBJ}
	$(CC) $(CFLAGS) $(LDFLAGS) ${CC1OBJ} -o $@

cc2:	${CC2OBJ}
	$(CC) $(CFLAGS) $(LDFLAGS) ${CC2OBJ} -o $@

mcommon1.o: mcommon.c
	$(CC) -c $(CFLAGS) $(IFLAGS) -DPCC1 mcommon.c -o mcommon1.o

common1.o: common.c
	$(CC) -c $(CFLAGS) $(IFLAGS) -DPCC1 common.c -o common1.o

mcommon2.o: mcommon.c
	$(CC) -c $(CFLAGS) $(IFLAGS) -DPCC2 mcommon.c -o mcommon2.o

common2.o: common.c
	$(CC) -c $(CFLAGS) $(IFLAGS) -DPCC2 common.c -o common2.o

.c.o:
	$(CC) -c $(CFLAGS) $(IFLAGS) $*.c

clean:
	/bin/rm -f cc cpp cc1 cc2 ${CCOBJ} ${CPPOBJ} ${CC1OBJ} ${CC2OBJ} \
	y.tab.h
