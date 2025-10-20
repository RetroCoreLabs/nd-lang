#
# C Preprocessor Makefile
#

CPPOBJ=cpp.o cpy.o yylex.o

all: cpp

cpp: ${CPPOBJ}
	$(CC) $(CFLAGS) $(LDFLAGS) ${CPPOBJ} -o $@
	cp cpp ../../../bin/

.c.o:
	$(CC) -c $(CFLAGS) $(IFLAGS) -I../common $*.c

clean:
	/bin/rm -f cpp ${CPPOBJ}

