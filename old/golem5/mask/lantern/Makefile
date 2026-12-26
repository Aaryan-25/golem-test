# lantern-menu: `make` builds ./lantern-menu and ./lantern-admin (and ./lantern, the desktop, when wlroots 0.19 is
# there) next to lantern.conf, fonts/ and info/, so they run from here. `sudo make install` puts them in /usr/local
# (needed for admin rows without a password).
# Needs: a C compiler, SDL3 and the OpenGL ES 3 headers; for lantern also wlroots 0.19 (see README.md).

# HOW THIS FILE WORKS (in plain words): "make" reads this file to know how to build each program.
# Each rule says: TARGET: the files it's made from, then (on lines starting with a tab) the command to make it.
# make only rebuilds a target when one of its files is newer than it.
# ?= means "use this unless you already set it" (e.g. CC=clang make); += means "add to it".
# CC: the C compiler. PREFIX: where "make install" puts things. CFLAGS: compiler options
# (-O2 optimise, -g debug info, -Wall/-Wextra warn about likely mistakes, -Isrc, and -I../outside/code for stb (code by others)).
# pkg-config tells the compiler where SDL3 and OpenGL ES are on this system. LDLIBS: libraries to link in
# (-lm maths, -lpthread threads).
CC      ?= cc
PREFIX  ?= /usr/local
CFLAGS  ?= -O2 -g
CFLAGS  += -std=gnu11 -Wall -Wextra -Wno-unused-parameter -Wno-format-truncation -Wno-missing-field-initializers \
           -Isrc -I../outside/code $(shell pkg-config --cflags sdl3 glesv2)
LDLIBS  += $(shell pkg-config --libs sdl3 glesv2) -lm -lpthread

# SRC: every .c file of lantern-menu (found automatically, so new files are built without editing this).
# HDR: the headers; if one changes, lantern-menu is rebuilt.
SRC     := $(wildcard src/*.c src/draw/*.c src/screens/*.c)
HDR     := $(wildcard src/*.h)

# lantern, the desktop (compositor/), needs wlroots 0.19: built when it's there, skipped when it isn't
# WLR_PC: the libraries the desktop needs. HAVE_WLR is "yes" only if wlroots 0.19 is installed
# (install.sh sets HAVE_WLR= to empty to skip the desktop on purpose).
WLR_PC   := wlroots-0.19 wayland-server xkbcommon libinput
HAVE_WLR := $(shell pkg-config --exists wlroots-0.19 && echo yes)

# "make" alone builds "all": the menu, the admin helper, and the desktop only when HAVE_WLR is yes.
all: lantern-menu lantern-admin $(if $(HAVE_WLR),lantern)

# lantern-menu: compile all of SRC into one program in one go.
lantern-menu: $(SRC) $(HDR)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(SRC) $(LDLIBS)

# the small helper that lets approved admin rows run without a password (src/admin/lantern-admin.c)
lantern-admin: src/admin/lantern-admin.c src/conf.c src/conf.h
	$(CC) -std=gnu11 -O2 -Wall -Wextra -Wno-format-truncation -Isrc -o $@ src/admin/lantern-admin.c src/conf.c

# the desktop: a small Wayland compositor (compositor/)
lantern: $(wildcard compositor/*.c compositor/*.h) src/conf.c src/conf.h compositor/xdg-shell-protocol.h
	$(CC) -std=gnu11 -O2 -g -Wall -Wextra -Wno-unused-parameter -Wno-format-truncation -Wno-missing-field-initializers \
	    -DWLR_USE_UNSTABLE -Isrc -Icompositor $(shell pkg-config --cflags $(WLR_PC)) \
	    -o $@ $(wildcard compositor/*.c) src/conf.c $(shell pkg-config --libs $(WLR_PC))

# xdg-shell-protocol.h is generated: wayland-scanner turns the protocol's description (an .xml file that comes
# with wayland-protocols) into a C header the desktop needs.
compositor/xdg-shell-protocol.h:
	wayland-scanner server-header $(shell pkg-config --variable=pkgdatadir wayland-protocols)/stable/xdg-shell/xdg-shell.xml $@

# compile every file without linking: a quick check that needs no SDL library, only its headers
# (make check SDL_INCLUDE=/path/to/SDL/include)
check:
	@for f in $(SRC); do $(CC) $(CFLAGS) $(if $(SDL_INCLUDE),-I$(SDL_INCLUDE)) -fsyntax-only $$f || exit 1; done; echo "all files compile"

# install: copy the programs into PREFIX/bin and the starter lantern.conf, guides, fonts and configs into
# PREFIX/share/lantern-menu. -D makes missing folders; 755 = runnable by all, 644 = readable by all.
# DESTDIR lets packagers install into a scratch folder instead of the real system.
install: all
	install -Dm755 lantern-menu $(DESTDIR)$(PREFIX)/bin/lantern-menu
	install -Dm755 lantern-admin $(DESTDIR)$(PREFIX)/bin/lantern-admin
	install -Dm755 lantern-machine $(DESTDIR)$(PREFIX)/bin/lantern-machine
	if [ -f lantern ]; then install -Dm755 lantern $(DESTDIR)$(PREFIX)/bin/lantern; fi
	install -Dm644 lantern.conf $(DESTDIR)$(PREFIX)/share/lantern-menu/lantern.conf
	mkdir -p $(DESTDIR)$(PREFIX)/share/lantern-menu && cp -r info fonts configs $(DESTDIR)$(PREFIX)/share/lantern-menu/

# clean: delete everything make built (and the generated header), so the next build starts fresh.
clean:
	rm -f lantern-menu lantern-admin lantern compositor/xdg-shell-protocol.h

# .PHONY: these names are actions, not files (so a file called "clean" wouldn't confuse make).
.PHONY: all check install clean
