#	$Id$
#
# Makefile.in for pcc-libs/csu
#



prefix = /usr/local
exec_prefix = ${prefix}
libdir = ${exec_prefix}/lib
srcdir = .

TARGOS = netbsd
TARGMACH = i386
TARGET = i386-unknown-netbsdelf11.1
VERSION = 1.2.0.DEVEL
PCCLIBDIR = $(libdir)/pcc/$(TARGET)/$(VERSION)/lib

CC = gcc
AS = as
CFLAGS += 

MFLAGS = AS="$(AS)" CC="$(CC)" MACH="$(TARGMACH)" CFLAGS="$(CFLAGS)" PCCLIBDIR="$(PCCLIBDIR)"

all clean install:
	if test -f $(srcdir)/$(TARGOS)/Makefile; then			\
		(cd $(srcdir)/$(TARGOS) && exec $(MAKE) $(MFLAGS) $@)	\
		    || exit $$?;					\
	fi

distclean: clean
	/bin/rm -f Makefile
