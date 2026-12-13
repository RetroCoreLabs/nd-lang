# Makefile for libnrf - ND-500 NRF (relocatable object format) utilities
# Library for walking NRF control groups, scanning modules/symbols, and
# reconstructing PSEG/DSEG content

CC = gcc
AR = ar
CFLAGS = -g -Wall -Wextra -I../../include
ARFLAGS = rcs

LIB = libnrf.a
OBJS = nrf_utils.o

TEST_BIN = nrf_test
TEST_SRC = nrf_test.c
NRF_SAMPLE = <drive-e>/Dev/Ronny/ND500/Microcode/nd-500-apf-lib-e.nrf

.PHONY: all clean test

all: $(LIB)

$(LIB): $(OBJS)
	$(AR) $(ARFLAGS) $@ $^

nrf_utils.o: nrf_utils.c ../../include/nrf_utils.h ../../include/nd500/nrf.h
	$(CC) $(CFLAGS) -c nrf_utils.c -o $@

$(TEST_BIN): $(TEST_SRC) $(LIB)
	$(CC) $(CFLAGS) $(TEST_SRC) -o $(TEST_BIN) -L. -lnrf

# Build and run the standalone sanity-check demo against the real APF library sample.
test: $(TEST_BIN)
	./$(TEST_BIN) $(NRF_SAMPLE)

clean:
	rm -f $(LIB) $(OBJS) $(TEST_BIN)
