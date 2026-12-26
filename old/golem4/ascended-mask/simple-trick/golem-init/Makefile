# golem-init: build it, put it in place, or tidy up.
# HOW THIS FILE FITS IN: "make" turns golem-init.c into the program golem-init.
#   make                     build it (CC can be changed, e.g.  make CC="gcc -static"  as Golem's recipe does)
#   make install DESTDIR=X   put it at X/sbin/golem-init (Golem's recipe uses the piece's folder as X)
#   make clean               remove the built program
# -Os = make it small; -Wall -Wextra = warn about anything suspicious while compiling.
CC ?= cc
CFLAGS ?= -Os -Wall -Wextra
DESTDIR ?=

golem-init: golem-init.c
	$(CC) $(CFLAGS) -o golem-init golem-init.c

install: golem-init
	install -Dm755 golem-init $(DESTDIR)/sbin/golem-init

clean:
	rm -f golem-init

.PHONY: install clean
