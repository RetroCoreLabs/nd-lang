#
# PCC Compiler Driver Makefile
#

# Configuration from top-level Makefile
TOOLPREFIX ?= nd500-

# Default to local bin directory (absolute path)
BINDIR ?= $(shell cd ../../.. && pwd)/bin

# Define pass locations for compiler
PASS_CFLAGS = -DPASS1NAME=\"$(BINDIR)/$(TOOLPREFIX)cc1\" \
              -DPASS2NAME=\"$(BINDIR)/$(TOOLPREFIX)cc2\" \
              -DCPPNAME=\"$(BINDIR)/$(TOOLPREFIX)cpp\" \
              -DASMNAME=\"$(BINDIR)/$(TOOLPREFIX)as\" \
              -DLDNAME=\"$(BINDIR)/$(TOOLPREFIX)ld\"

CCOBJ=V_pcc.o cc.o
TARGET=$(TOOLPREFIX)cc

all: $(TARGET)

$(TARGET): ${CCOBJ}
	$(CC) $(CFLAGS) $(LDFLAGS) ${CCOBJ} -o $@
	cp $(TARGET) ../../../bin/

.c.o:
	$(CC) -c $(CFLAGS) $(PASS_CFLAGS) $(IFLAGS) -I../common $*.c

clean:
	/bin/rm -f $(TARGET) cc ${CCOBJ}

