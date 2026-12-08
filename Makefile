# --------------------------------------------------------------------------
#
# Tiny C Compiler Makefile
#

ifeq ($(origin TOP)$(wildcard config.mak)$(if $(wildcard build/config.mak),,none),undefined)
 DELEGATE = $(or $(MAKECMDGOALS),all)
$(firstword $(DELEGATE)):
	@$(MAKE) --no-print-directory -C build $(MAKECMDGOALS)
$(filter-out $(firstword $(DELEGATE)),$(DELEGATE)):
	@:
.PHONY: $(DELEGATE)
else

ifndef TOP
 TOP = .
 INCLUDED = no
endif

ifeq ($(findstring $(MAKECMDGOALS),clean distclean fmt),)
 include $(TOP)/config.mak
endif

ifeq (-$(GCC_MAJOR)-$(findstring $(GCC_MINOR),56789)-,-4--)
 CFLAGS += -D_FORTIFY_SOURCE=0
endif

LIBBRIM = libbrim.a
LIBBRIM1 = libbrim1.a
LINK_LIBBRIM =
LIBS =
CFLAGS += $(CPPFLAGS)
VPATH = $(TOPSRC)
-LBRIM = $(TOP)/$(LIBBRIM)

ifdef CONFIG_WIN32
 CFG = -win
 ifneq ($(CONFIG_static),yes)
  LIBBRIM = libbrim$(DLLSUF)
  LIBBRIMDEF = libbrim.def
 endif
 ifneq ($(CONFIG_debug),yes)
  ifneq ($(CC_NAME),clang)
   LDFLAGS += -s
  endif
 endif
 NATIVE_TARGET = $(if $(findstring arm64,$(ARCH)),arm64-win32,$(ARCH)-win$(if $(findstring arm,$(ARCH)),ce,32))
else
 CFG = -unx
 LIBS+=-lm
 ifneq ($(CONFIG_ldl),no)
  LIBS+=-ldl
 endif
 ifneq ($(CONFIG_pthread),no)
  LIBS+=-lpthread
 endif
 # make libbrim as static or dynamic library?
 ifeq ($(CONFIG_static),no)
  LIBBRIM=libbrim$(DLLSUF)
  export LD_LIBRARY_PATH := $(CURDIR)/$(TOP)
  ifneq ($(CONFIG_rpath),no)
    ifndef CONFIG_OSX
      LINK_LIBBRIM += -Wl,-rpath,"$(libdir)"
    else
      # macOS doesn't support env-vars libdir out of the box - which we need for
      # `make test' when libbrim.dylib is used (configure --disable-static), so
      # we bake a relative path into the binary. $libdir is used after install.
      LINK_LIBBRIM += -Wl,-rpath,"@executable_path/$(TOP)" -Wl,-rpath,"$(libdir)"
      # -current/compatibility_version must not contain letters.
      MACOS_DYLIB_VERSION := $(firstword $(subst rc, ,$(VERSION)))
      DYLIBVER += -current_version $(MACOS_DYLIB_VERSION)
      DYLIBVER += -compatibility_version $(MACOS_DYLIB_VERSION)
    endif
  endif
 endif
 NATIVE_TARGET = $(ARCH)
 ifdef CONFIG_OSX
  NATIVE_TARGET = $(ARCH)-osx
  ifneq ($(CC_NAME),brim)
    LDFLAGS += -flat_namespace
    ifneq (1,$(shell expr $(GCC_MAJOR) ">=" 15))
      LDFLAGS += -undefined warning # depreciated in clang >= 15.0
    endif
  endif
  export MACOSX_DEPLOYMENT_TARGET := 10.6
 endif
endif

# run local version of brim with local libraries and includes
BRIMFLAGS-unx = -B$(TOP) -I$(TOPSRC)/include -I$(TOPSRC) -I$(TOP)
BRIMFLAGS-win = -B$(TOPSRC)/win32 -I$(TOPSRC)/include -I$(TOPSRC) -I$(TOP) -L$(TOP)
BRIMFLAGS = $(BRIMFLAGS$(CFG))
BRIM_LOCAL = $(TOP)/brim$(EXESUF)
BRIM = $(BRIM_LOCAL) $(BRIMFLAGS)

# run tests with the installed brim instead
ifdef TESTINSTALL
  BRIM_LOCAL = $(bindir)/brim
  BRIMFLAGS-unx = -I$(TOP)
  BRIMFLAGS-win = -B$(bindir) -I$(TOP)
  -LBRIM = $(libdir)/$(LIBBRIM) $(LINK_LIBBRIM)
endif

CFLAGS_P = $(CFLAGS) -pg -static -DCONFIG_BRIM_STATIC -DBRIM_PROFILE
LIBS_P = $(LIBS)
LDFLAGS_P = $(LDFLAGS)

DEF-i386           = -DBRIM_TARGET_I386
DEF-i386-win32     = -DBRIM_TARGET_I386 -DBRIM_TARGET_PE
DEF-i386-OpenBSD   = $(DEF-i386) -DTARGETOS_OpenBSD
DEF-x86_64         = -DBRIM_TARGET_X86_64
DEF-x86_64-win32   = -DBRIM_TARGET_X86_64 -DBRIM_TARGET_PE
DEF-x86_64-osx     = -DBRIM_TARGET_X86_64 -DBRIM_TARGET_MACHO
DEF-arm-fpa        = -DBRIM_TARGET_ARM
DEF-arm-fpa-ld     = -DBRIM_TARGET_ARM -DLDOUBLE_SIZE=12
DEF-arm-vfp        = -DBRIM_TARGET_ARM -DBRIM_ARM_VFP
DEF-arm-eabi       = -DBRIM_TARGET_ARM -DBRIM_ARM_VFP -DBRIM_ARM_EABI
DEF-arm-eabihf     = $(DEF-arm-eabi) -DBRIM_ARM_HARDFLOAT
DEF-arm            = $(DEF-arm-eabihf)
DEF-arm-NetBSD     = $(DEF-arm-eabihf) -DTARGETOS_NetBSD
DEF-arm-wince      = $(DEF-arm-eabihf) -DBRIM_TARGET_PE
DEF-arm64          = -DBRIM_TARGET_ARM64
DEF-arm64-osx      = $(DEF-arm64) -DBRIM_TARGET_MACHO
DEF-arm64-FreeBSD  = $(DEF-arm64) -DTARGETOS_FreeBSD
DEF-arm64-NetBSD   = $(DEF-arm64) -DTARGETOS_NetBSD
DEF-arm64-OpenBSD  = $(DEF-arm64) -DTARGETOS_OpenBSD
DEF-arm64-win32    = $(DEF-arm64) -DBRIM_TARGET_PE
DEF-riscv64        = -DBRIM_TARGET_RISCV64
DEF-c67            = -DBRIM_TARGET_C67 -w # disable warnigs
DEF-x86_64-FreeBSD = $(DEF-x86_64) -DTARGETOS_FreeBSD
DEF-x86_64-NetBSD  = $(DEF-x86_64) -DTARGETOS_NetBSD
DEF-x86_64-OpenBSD = $(DEF-x86_64) -DTARGETOS_OpenBSD

ifeq ($(INCLUDED),no)
# --------------------------------------------------------------------------
# running top Makefile

PROGS = brim$(EXESUF)
BRIMLIBS = $(LIBBRIMDEF) $(LIBBRIM) $(LIBBRIM1)
BRIMDOCS = brim.1 brim-doc.html brim-doc.info

all: $(PROGS) $(BRIMLIBS) $(BRIMDOCS)

# cross compiler targets to build
BRIM_X = i386 x86_64 i386-win32 x86_64-win32 x86_64-osx arm arm64 arm64-win32 arm-wince c67
BRIM_X += riscv64 arm64-osx
# BRIM_X += arm-fpa arm-fpa-ld arm-vfp arm-eabi

# cross libbrim1.a targets to build
LIBBRIM1_X = $(filter-out c67,$(BRIM_X))

PROGS_CROSS = $(foreach X,$(BRIM_X),$X-brim$(EXESUF))
LIBBRIM1_CROSS = $(foreach X,$(LIBBRIM1_X),$X-libbrim1.a)

# build cross compilers & libs
cross: $(LIBBRIM1_CROSS) $(PROGS_CROSS)

# build specific cross compiler & lib
cross-%: %-brim$(EXESUF) %-libbrim1.a ;

install: ; @$(MAKE) --no-print-directory  install$(CFG)
install-strip: ; @$(MAKE) --no-print-directory  install$(CFG) CONFIG_strip=yes
uninstall: ; @$(MAKE) --no-print-directory uninstall$(CFG)

ifdef CONFIG_cross
all : cross
endif

# --------------------------------------------
T = $(or $(CROSS_TARGET),$(NATIVE_TARGET))
X = $(if $(CROSS_TARGET),$(CROSS_TARGET)-)

ifneq ($(T),$(NATIVE_TARGET))
$(if $(DEF-$T),,$(error error: unknown target: '$T'))
ifneq ($(CONFIG_WIN32),yes)
DEF-win = -DCONFIG_BRIMDIR="\"$(brimdir)/win32\""
endif
# some default config for cross compilers
TRIPLET-i386 = i686-linux-gnu
TRIPLET-x86_64 = x86_64-linux-gnu
TRIPLET-arm = arm-linux-gnueabihf
TRIPLET-arm64 = aarch64-linux-gnu
TRIPLET-riscv64 = riscv64-linux-gnu
ifneq ($(TRIPLET-$T),)
# assume support files in "/usr/<triplet>"
ROOT-$T = /usr/$(TRIPLET-$T)
INC-$T = {B}/include:{R}/include
LIB-$T = {R}/lib:{B}
CRT-$T = {R}/lib
endif
DEFINES += $(DEF-$T)
DEFINES += $(if $(ROOT-$T),-DCONFIG_SYSROOT="\"$(ROOT-$T)\"")
DEFINES += $(if $(CRT-$T),-DCONFIG_BRIM_CRTPREFIX="\"$(CRT-$T)\"")
DEFINES += $(if $(LIB-$T),-DCONFIG_BRIM_LIBPATHS="\"$(LIB-$T)\"")
DEFINES += $(if $(INC-$T),-DCONFIG_BRIM_SYSINCLUDEPATHS="\"$(INC-$T)\"")
DEFINES += $(if $(ELF-$T),-DCONFIG_BRIM_ELFINTERP="\"$(ELF-$T)\"")
DEFINES += $(DEF-$(or $(findstring win,$T),unx))
DEFINES += -DCONFIG_BRIM_CROSSPREFIX="\"$X\""
endif

# include custom configuration (see make help)
-include config-extra.mak

# so one can use: make EXTRA-DEFS=...
DEFINES += $(EXTRA-DEFS)

# find config.h with 'out of tree' builds
DEFINES += -I$(TOP)

CORE_FILES = brim.c brimtools.c libbrim.c brimpp.c brimgen.c brimdbg.c brimelf.c brimasm.c brimrun.c
CORE_FILES += brim.h config.h libbrim.h brimtok.h
i386_FILES = $(CORE_FILES) i386-gen.c i386-link.c i386-asm.c i386-asm.h i386-tok.h
i386-win32_FILES = $(i386_FILES) brimpe.c
x86_64_FILES = $(CORE_FILES) x86_64-gen.c x86_64-link.c i386-asm.c x86_64-asm.h
x86_64-win32_FILES = $(x86_64_FILES) brimpe.c
x86_64-osx_FILES = $(x86_64_FILES) brimmacho.c
arm_FILES = $(CORE_FILES) arm-gen.c arm-link.c arm-asm.c arm-tok.h
arm-wince_FILES = $(arm_FILES) brimpe.c
arm-fpa_FILES     = $(arm_FILES)
arm-fpa-ld_FILES  = $(arm_FILES)
arm-vfp_FILES     = $(arm_FILES)
arm-eabi_FILES    = $(arm_FILES)
arm-eabihf_FILES  = $(arm_FILES)
arm64_FILES = $(CORE_FILES) arm64-gen.c arm64-link.c arm64-asm.c arm64-tok.h
arm64-osx_FILES = $(arm64_FILES) brimmacho.c
arm64-win32_FILES = $(arm64_FILES) brimpe.c
c67_FILES = $(CORE_FILES) c67-gen.c c67-link.c brimcoff.c
riscv64_FILES = $(CORE_FILES) riscv64-gen.c riscv64-link.c riscv64-asm.c

BRIMDEFS_H$(subst yes,,$(CONFIG_predefs)) = brimdefs_.h

# libbrim sources
LIBBRIM_SRC = $(filter-out brim.c brimtools.c,$(filter %.c,$($T_FILES)))

ifeq ($(ONE_SOURCE),yes)
LIBBRIM_OBJ = $(X)libbrim.o
LIBBRIM_INC = $($T_FILES)
BRIM_FILES = $(X)brim.o
$(X)brim.o $(X)libbrim.o : $(BRIMDEFS_H)
else
LIBBRIM_OBJ = $(patsubst %.c,$(X)%.o,$(LIBBRIM_SRC))
LIBBRIM_INC = $(filter %.h %-gen.c %-link.c,$($T_FILES))
BRIM_FILES = $(X)brim.o $(LIBBRIM_OBJ)
$(X)brimpp.o : $(BRIMDEFS_H)
$(X)libbrim.o : DEFINES += -DONE_SOURCE=0
$(CROSS_TARGET)-brim.o : DEFINES += -DONE_SOURCE=0
endif
# native brim always made from brim.o and libbrim.[so|a]
brim.o : DEFINES += -DONE_SOURCE=0

GITHASH:=$(shell git rev-parse --abbrev-ref HEAD 2>/dev/null || echo no)
ifneq ($(GITHASH),no)
GITHASH:=$(shell git log -1 --date=short --pretty='format:%cd $(GITHASH)@%h')
GITMODF:=$(shell git diff --quiet || echo '*')
DEF_GITHASH:= -DBRIM_GITHASH="\"$(GITHASH)$(GITMODF)\""
endif

ifeq ($(CONFIG_debug),yes)
CFLAGS += -g
LDFLAGS += -g
endif

# convert "include/brimdefs.h" to "brimdefs_.h"
%_.h : include/%.h c2str.exe
	$S./c2str.exe $< $@

c2str.exe : conftest.c
	$S$(CC) -DC2STR $< -o $@

# target specific object rule
$(X)%.o : %.c $(LIBBRIM_INC)
	$S$(CC) -o $@ -c $< $(addsuffix ,$(DEFINES) $(CFLAGS))

# additional dependencies
$(X)brim.o : brimtools.c
$(X)brim.o : DEFINES += $(DEF_GITHASH)

# Host Tiny C Compiler
brim$(EXESUF): brim.o $(LIBBRIM)
	$S$(CC) -o $@ $^ $(addsuffix ,$(LIBS) $(LDFLAGS) $(LINK_LIBBRIM))

# Cross Tiny C Compilers
# (the BRIMDEFS_H dependency is only necessary for parallel makes,
# ala 'make -j x86_64-brim i386-brim brim', which would create multiple
# c2str.exe and brimdefs_.h files in parallel, leading to access errors.
# This forces it to be made only once.  Make normally tracks multiple paths
# to the same goals and only remakes it once, but that doesn't work over
# sub-makes like in this target)
%-brim$(EXESUF): $(BRIMDEFS_H) FORCE
	@$(MAKE) --no-print-directory $@ CROSS_TARGET=$* ONE_SOURCE=$(or $(ONE_SOURCE),yes)

$(CROSS_TARGET)-brim$(EXESUF): $(BRIM_FILES)
	$S$(CC) -o $@ $^ $(LIBS) $(LDFLAGS)

# profiling version
brim_p$(EXESUF): $($T_FILES)
	$S$(CC) -o $@ $< $(DEFINES) $(CFLAGS_P) $(LIBS_P) $(LDFLAGS_P)

# static libbrim library
libbrim.a: $(LIBBRIM_OBJ)
	$S$(AR) rcs $@ $^

ifeq ($(CC_NAME)-$(ARCH),clang-x86_64)
# avoid 32-bit relocations in libbrim.a for its usage with brim -run
libbrim.a: override CFLAGS += -fPIC
endif

# dynamic libbrim library
libbrim.so: $(LIBBRIM_OBJ)
	$S$(CC) -shared -Wl,-soname,$@ -o $@ $^ $(LIBS) $(LDFLAGS)

libbrim.so: override CFLAGS += -fPIC
libbrim.so: override LDFLAGS += -fPIC

# OSX dynamic libbrim library
libbrim.dylib: $(LIBBRIM_OBJ)
	$S$(CC) -dynamiclib $(DYLIBVER) -install_name @rpath/$@ -o $@ $^ $(LDFLAGS) 

# OSX libbrim.dylib (without rpath/ prefix)
libbrim.osx: $(LIBBRIM_OBJ)
	$S$(CC) -shared -install_name libbrim.dylib -o libbrim.dylib $^ $(LDFLAGS) 

# windows dynamic libbrim library
libbrim.dll : $(LIBBRIM_OBJ)
	$S$(CC) -shared -o $@ $^ $(LDFLAGS)
libbrim.dll : DEFINES += -DLIBBRIM_AS_DLL

# import file for windows libbrim.dll
libbrim.def : libbrim.dll brim$(EXESUF)
	$S$(XBRIM) -impdef $< -o $@
XBRIM ?= ./brim$(EXESUF)

# TinyCC runtime libraries
libbrim1.a : brim$(EXESUF) FORCE
	@$(MAKE) -C lib

# Cross libbrim1.a
%-libbrim1.a : %-brim$(EXESUF) FORCE
	@$(MAKE) -C lib CROSS_TARGET=$*

.PRECIOUS: %-libbrim1.a
FORCE:

# WHICH = which $1 2>/dev/null
# some versions of gnu-make do not recognize 'command' as a shell builtin
WHICH = sh -c 'command -v $1'

run-if = $(if $(shell $(call WHICH,$1)),$S $1 $2,@echo "(skipping $@ - no $1)")
S = $(if $(findstring yes,$(SILENT)),@$(info * $@))

# --------------------------------------------------------------------------
# documentation and man page
brim-doc.html: brim-doc.texi
	$(call run-if,makeinfo,--no-split --html --number-sections -o $@ $<)

brim-doc.info: brim-doc.texi
	$(call run-if,makeinfo,$< || true)

brim.1 : brim-doc.pod
	$(call run-if,pod2man,--section=1 --center="Tiny C Compiler" \
		--release="$(VERSION)" $< >$@)
%.pod : %.texi
	$(call run-if,perl,$(TOPSRC)/texi2pod.pl $< $@)

doc : $(BRIMDOCS)

# --------------------------------------------------------------------------
# install

INSTALL = install -m 644
INSTALLBIN = install -m 755 $(STRIP_$(CONFIG_strip))
STRIP_yes = -s

LIBBRIM1_W = $(filter %-win32-libbrim1.a %-wince-libbrim1.a,$(LIBBRIM1_CROSS))
LIBBRIM1_U = $(filter-out $(LIBBRIM1_W),$(wildcard *-libbrim1.a))
IB = $(if $1,$(IM) mkdir -p $2 && $(INSTALLBIN) $1 $2)
IBw = $(call IB,$(wildcard $1),$2)
IF = $(if $1,$(IM) mkdir -p $2 && $(INSTALL) $1 $2)
IFw = $(call IF,$(wildcard $1),$2)
IR = $(IM) mkdir -p $2 && cp -r $1/. $2
IM = @echo "-> $2 : $1" ;
BINCHECK = $(if $(wildcard $(PROGS) *-brim$(EXESUF)),,@echo "Makefile: nothing found to install" && exit 1)

EXTRA_O = runmain.o bt-exe.o bt-dll.o bt-log.o bcheck.o

# install progs & libs
install-unx:
	$(call BINCHECK)
	$(call IBw,$(PROGS) *-brim,"$(bindir)")
	$(call IFw,$(LIBBRIM1) $(EXTRA_O) $(LIBBRIM1_U),"$(brimdir)")
	$(call IF,$(TOPSRC)/include/*.h $(TOPSRC)/brimlib.h,"$(brimdir)/include")
	$(call $(if $(findstring .so,$(LIBBRIM)),IBw,IFw),$(LIBBRIM),"$(libdir)")
	$(call IF,$(TOPSRC)/libbrim.h,"$(includedir)")
	$(call IFw,brim.1,"$(mandir)/man1")
	$(call IFw,brim-doc.info,"$(infodir)")
	$(call IFw,brim-doc.html,"$(docdir)")
ifneq "$(wildcard $(LIBBRIM1_W))" ""
	$(call IFw,$(TOPSRC)/win32/lib/*.def $(LIBBRIM1_W),"$(brimdir)/win32/lib")
	$(call IR,$(TOPSRC)/win32/include,"$(brimdir)/win32/include")
	$(call IF,$(TOPSRC)/include/*.h $(TOPSRC)/brimlib.h,"$(brimdir)/win32/include")
endif

# uninstall
uninstall-unx:
	@rm -fv $(addprefix "$(bindir)/",$(PROGS) $(PROGS_CROSS))
	@rm -fv $(addprefix "$(libdir)/", libbrim*.a libbrim*.so libbrim.dylib)
	@rm -fv $(addprefix "$(includedir)/", libbrim.h)
	@rm -fv "$(mandir)/man1/brim.1" "$(infodir)/brim-doc.info"
	@rm -fv "$(docdir)/brim-doc.html"
	@rm -frv "$(brimdir)"

# install progs & libs on windows
install-win:
	$(call BINCHECK)
	$(call IBw,$(PROGS) *-brim.exe libbrim.dll,"$(bindir)")
	$(call IF,$(TOPSRC)/win32/lib/*.def,"$(brimdir)/lib")
	$(call IFw,libbrim1.a $(EXTRA_O) $(LIBBRIM1_W),"$(brimdir)/lib")
	$(call IF,$(TOPSRC)/include/*.h $(TOPSRC)/brimlib.h,"$(brimdir)/include")
	$(call IR,$(TOPSRC)/win32/include,"$(brimdir)/include")
	$(call IR,$(TOPSRC)/win32/examples,"$(brimdir)/examples")
	$(call IF,$(TOPSRC)/tests/libbrim_test.c,"$(brimdir)/examples")
	$(call IFw,$(TOPSRC)/libbrim.h libbrim.def libbrim.a,"$(libdir)")
	$(call IFw,$(TOPSRC)/win32/brim-win32.txt brim-doc.html,"$(docdir)")
ifneq "$(wildcard $(LIBBRIM1_U))" ""
	$(call IFw,$(LIBBRIM1_U),"$(brimdir)/lib")
	$(call IF,$(TOPSRC)/include/*.h $(TOPSRC)/brimlib.h,"$(brimdir)/lib/include")
endif

# uninstall on windows
uninstall-win:
	@rm -fv $(foreach P,libbrim*.dll $(PROGS) *-brim.exe,"$(bindir)"/$P)
	@rm -fr $(foreach P,doc examples include lib libbrim,"$(brimdir)"/$P/*)
	@rm -frv $(foreach P,doc examples include lib libbrim,"$(brimdir)"/$P)

# the msys-git shell works to configure && make except it does not have install
ifeq ($(OS),Windows_NT)
ifeq ($(shell $(call WHICH,install) || echo no),no)
INSTALL = cp
INSTALLBIN = cp
endif
endif

# --------------------------------------------------------------------------
# other stuff

TAGFILES = *.[ch] include/*.h lib/*.[chS]
tags : ; ctags $(TAGFILES)
# cannot have both tags and TAGS on windows
ETAGS : ; etags $(TAGFILES)

# create release tarball from *current* git branch (including brim-doc.html
# and converting two files to CRLF)
BRIM-VERSION = brim-$(VERSION)
BRIM-VERSION = tinycc-mob-$(shell git rev-parse --short=7 HEAD)
tar:    brim-doc.html
	mkdir -p $(BRIM-VERSION)
	( cd $(BRIM-VERSION) && git --git-dir ../.git checkout -f )
	cp brim-doc.html $(BRIM-VERSION)
	for f in brim-win32.txt build-brim.bat ; do \
	    cat win32/$$f | sed 's,\(.*\),\1\r,g' > $(BRIM-VERSION)/win32/$$f ; \
	done
	tar cjf $(BRIM-VERSION).tar.bz2 $(BRIM-VERSION)
	rm -rf $(BRIM-VERSION)
	git reset

config.mak:
	$(if $(wildcard $@),,@echo "Please run ./configure." && exit 1)

# run all tests
test:
	@$(MAKE) -C tests
# run test(s) from tests2 subdir (see make help)
tests2.%:
	@$(MAKE) -C tests/tests2 $@
# run test(s) from testspp subdir (see make help)
testspp.%:
	@$(MAKE) -C tests/pp $@
# run tests with code coverage
tcov-tes% : brim_c$(EXESUF)
	@rm -f $<.tcov
	@$(MAKE) --no-print-directory BRIM_LOCAL=$(CURDIR)/$< tes$*
brim_c$(EXESUF): $($T_FILES)
	$S$(BRIM) brim.c -o $@ -ftest-coverage $(DEFINES) $(LIBS)
# run tests with sanitize option
sani-tes% : brim_s$(EXESUF)
	@$(MAKE) --no-print-directory BRIM_LOCAL=$(CURDIR)/$< tes$*
brim_s$(EXESUF): $($T_FILES)
	$S$(CC) brim.c -o $@ -fsanitize=address,undefined $(DEFINES) $(CFLAGS) $(LDFLAGS) $(LIBS)
# test the installed brim instead
test-install: $(BRIMDEFS_H)
	@$(MAKE) -C tests TESTINSTALL=yes #_all

clean:
	@rm -f brim *-brim brim_p brim_c brim_s
	@rm -f tags ETAGS *.o *.a *.so* *.out *.log lib*.def *.exe *.dll
	@rm -f a.out *.dylib *_.h *.pod *.tcov
	@$(MAKE) -s -C lib $@
	@$(MAKE) -s -C tests $@

distclean: clean
	@rm -vf config.h config.mak config.texi
	@rm -vf $(BRIMDOCS)

fmt:
	@sh $(dir $(realpath $(firstword $(MAKEFILE_LIST))))fmt.sh

.PHONY: all clean test tar tags ETAGS doc distclean install uninstall fmt FORCE

help:
	@echo "make"
	@echo "   build native compiler (from separate objects)"
	@echo "make ONE_SOURCE=no/yes SILENT=no/yes"
	@echo "   force building from separate/one object(s), less/more silently"
	@echo "make cross-TARGET"
	@echo "   build one specific cross compiler for 'TARGET'. Currently supported:"
	@echo "   $(wordlist 1,8,$(BRIM_X))"
	@echo "   $(wordlist 9,99,$(BRIM_X))"
	@echo "make cross"
	@echo "   build all cross compilers"
	@echo "make test"
	@echo "   run all tests"
	@echo "make tests2.all / make tests2.37 / make tests2.37+"
	@echo "   run all/single test(s) from tests2, optionally update .expect"
	@echo "make testspp.all / make testspp.17"
	@echo "   run all/single test(s) from tests/pp"
	@echo "make tcov-test / tcov-tests2.37 / tcov-testspp.17"
	@echo "   run tests as above with code coverage. After test(s) see brim_c$(EXESUF).tcov"
	@echo "make sani-test / sani-tests2.37 / sani-testspp.17"
	@echo "   run tests as above with sanitize option."
	@echo "make test-install"
	@echo "   run tests with the installed brim"
	@echo "Other supported make targets:"
	@echo "   install install-strip uninstall doc [dist]clean tags ETAGS tar help"
	@echo "Custom configuration:"
	@echo "   The makefile includes a file 'config-extra.mak' if it is present."
	@echo "   This file may contain some custom configuration.  For example to"
	@echo "   configure the search paths for a cross-compiler, assuming the"
	@echo "   support files in /usr/i686-linux-gnu:"
	@echo "      ROOT-i386 = /usr/i686-linux-gnu"
	@echo "      CRT-i386  = {R}/lib"
	@echo "      LIB-i386  = {B}:{R}/lib"
	@echo "      INC-i386  = {B}/include:{R}/include (*)"
	@echo "      DEF-i386  += -D__linux__"
	@echo "   Or also, for the cross platform files in /usr/<triplet>"
	@echo "      TRIPLET-i386 = i686-linux-gnu"
	@echo "   (*) brim replaces {B} by 'brimdir' and {R} by 'CONFIG_SYSROOT'"

# --------------------------------------------------------------------------
endif # ($(INCLUDED),no)

endif
