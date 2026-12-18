PREFIX ?= /usr
BUILDDIR ?= build

all:
	cmake -S . -B $(BUILDDIR) -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=$(PREFIX)
	cmake --build $(BUILDDIR) --parallel

install:
	@test -f $(BUILDDIR)/CMakeCache.txt || { echo "run make first" >&2; exit 1; }
	DESTDIR="$(DESTDIR)" cmake --install $(BUILDDIR)

clean:
	rm -rf $(BUILDDIR)

.PHONY: all install clean
