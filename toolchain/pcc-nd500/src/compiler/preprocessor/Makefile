#
# C Preprocessor Makefile
#

TOOLPREFIX ?= nd500-

CPPOBJ=cpp.o cpy.o yylex.o

TARGET=$(TOOLPREFIX)cpp

all: $(TARGET)

$(TARGET): ${CPPOBJ}
	$(CC) $(CFLAGS) $(LDFLAGS) ${CPPOBJ} -o $@
	cp $(TARGET) ../../../bin/

.c.o:
	$(CC) -c $(CFLAGS) $(IFLAGS) -I../common $*.c

clean:
	/bin/rm -f $(TARGET) cpp ${CPPOBJ}

