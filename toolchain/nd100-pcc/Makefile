#	$Id: Makefile.in,v 1.9 2011/06/07 13:56:05 plunky Exp $
#
# Makefile.in for top-level of pcc.
#



ALL_SUBDIRS=	cc
DIST_SUBDIRS=	$(ALL_SUBDIRS) f77

all install clean:
	@for subdir in $(ALL_SUBDIRS); do \
		_nextdir_=$${_thisdir_+$$_thisdir_/}$$subdir; \
		echo "===> $$_nextdir_"; \
		(_thisdir_=$$_nextdir_; export _thisdir_; cd $$subdir && \
		    exec $(MAKE) $(MFLAGS) $@) || exit $$?; \
		echo "<=== $$_nextdir_"; \
	done

PREFIX ?= /usr/local

# Create symlinks so the PCC driver can find nd100-as and nd100-ld
# The driver calls nd100-nd-bsd-as and nd100-nd-bsd-ld (compiled into config.h),
# but the actual binaries are nd100-as and nd100-ld.
install-symlinks:
	ln -sf nd100-as $(DESTDIR)$(PREFIX)/bin/nd100-nd-bsd-as
	ln -sf nd100-ld $(DESTDIR)$(PREFIX)/bin/nd100-nd-bsd-ld
	@echo "Created symlinks: nd100-nd-bsd-as -> nd100-as, nd100-nd-bsd-ld -> nd100-ld"

tests: all
	@echo "===> tests/nd100 (compile level)"
	@tests/nd100/run_tests.sh --quiet
	@echo "===> tests/nd100 (run level)"
	@tests/nd100/run_tests.sh --level=run --quiet
	@echo "===> tests/nd100 (menu test)"
	@tests/nd100/build_menu_test.sh

docs: tools/pcc-docgen
	mkdir -p docs/pcc-nd100-backend
	tools/pcc-docgen --srcdir=. --outdir=docs/pcc-nd100-backend
	tools/build-pdf.sh

tools/pcc-docgen: tools/pcc-docgen.c
	$(CC) -O2 -Wall -Wno-format-truncation -o $@ $<

clean-docs:
	rm -rf docs/pcc-nd100-backend tools/pcc-docgen

distclean:
	@for subdir in $(DIST_SUBDIRS); do \
		_nextdir_=$${_thisdir_+$$_thisdir_/}$$subdir; \
		echo "===> $$_nextdir_"; \
		(_thisdir_=$$_nextdir_; export _thisdir_; cd $$subdir && \
		    exec $(MAKE) $(MFLAGS) $@) || exit $$?; \
		echo "<=== $$_nextdir_"; \
	done
	rm -rf Makefile config.log stamp-h1 config.status \
	    configure.lineno config.h autom4te.cache
