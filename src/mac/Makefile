# mac - host-side MAC assembler for ND-100 style text (NORD-10 MAC, "MAC - 14. MARS 1978").
# The source and its git history come from the TSS repository (folder mac-c); the TSS image
# builds are not here, they are in TSS (docs/plan-npl-mac-editor.md phase 6).
#
#   make            -> mac (driver) + test_mac (unit tests)   [default]
#   make test       -> build and run the unit test suite
#   make clean      -> remove the build directory
#
# Layout:
#   src/      the assembler itself (split by section; see src/mac_internal.h)
#   tests/    the unit-test binary's source
#   BUILDDIR  ALL generated output - objects and both executables. Disposable.
#             Default build/ here; a caller may give an absolute path
#             (TSS gives mac-c/build of its own tree, so its scripts keep their paths).
#
# The same sources are also built by CMakeLists.txt in this folder (the nd-lang build);
# this Makefile exists because the TSS workflow is plain make in WSL with nothing else installed.

CC       = gcc
CFLAGS   = -std=c99 -Wall -Wextra -O2 -Isrc
SRCDIR   = src
TESTDIR  = tests
BUILDDIR = build

# The assembler core, shared by mac and test_mac. mac_permsym.c is
# GENERATED from the real MAC.BPUN - do not hand-edit it.
CORE_SRC = $(SRCDIR)/mac_symtab.c $(SRCDIR)/mac_expr.c   $(SRCDIR)/mac_macro.c \
           $(SRCDIR)/mac_cmd.c    $(SRCDIR)/mac_stmt.c   $(SRCDIR)/mac_api.c   \
           $(SRCDIR)/mac_bpun.c   $(SRCDIR)/mac_brf.c   $(SRCDIR)/mac_permsym.c
CORE_OBJ = $(patsubst $(SRCDIR)/%.c,$(BUILDDIR)/%.o,$(CORE_SRC))

MAC      = $(BUILDDIR)/mac
TEST_MAC = $(BUILDDIR)/test_mac

# Default goal: build the tool and the tests.
.DEFAULT_GOAL := tools
tools: $(MAC) $(TEST_MAC)

# Named goals for the two binaries, so a caller can ask for one of them.
mac: $(MAC)
test_mac: $(TEST_MAC)

$(BUILDDIR):
	mkdir -p $(BUILDDIR)

$(BUILDDIR)/%.o: $(SRCDIR)/%.c $(SRCDIR)/mac.h $(SRCDIR)/mac_internal.h | $(BUILDDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILDDIR)/main.o: $(SRCDIR)/main.c $(SRCDIR)/mac.h | $(BUILDDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILDDIR)/test_mac.o: $(TESTDIR)/test_mac.c $(SRCDIR)/mac.h | $(BUILDDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(MAC): $(CORE_OBJ) $(BUILDDIR)/main.o
	$(CC) $(CFLAGS) -o $@ $^

$(TEST_MAC): $(CORE_OBJ) $(BUILDDIR)/test_mac.o
	$(CC) $(CFLAGS) -o $@ $^

# The tests write their scratch files (mac_test_*) into the current directory and remove
# them again; run from the build directory so a failed run leaves them there, not here.
test: $(TEST_MAC)
	cd $(BUILDDIR) && ./test_mac

clean:
	rm -rf $(BUILDDIR)
	rm -f mac_test_*.bin mac_test_*.bpun mac_test_*.symb

.PHONY: tools mac test_mac test clean
