#
# Tiny C Compiler Makefile - tests
#

TOP = ..
include $(TOP)/Makefile
VPATH = $(TOPSRC)/tests $(TOPSRC)
CFLAGS := $(filter-out -g% -O%,$(CFLAGS)) -I$(TOPSRC) -I$(TOP) $(LDFLAGS)

# what tests to run
TESTS = \
 hello-exe \
 hello-run \
 libtest \
 libtest_mt \
 test3 \
 abitest \
 asm-c-connect-test \
 vla_test-run \
 tests2-dir \
 pp-dir \
 memtest \
 dlltest \
 cross-test

# test4_static -- Not all relocation types are implemented yet.
# asmtest / asmtest2 -- minor differences with gcc

ifeq ($(CONFIG_backtrace),no)
 TESTS := $(filter-out libtest_mt, $(TESTS))
else ifneq ($(CONFIG_bcheck),no)
 TESTS += btest test1b brimb
endif
ifeq ($(CONFIG_dll),no)
 TESTS := $(filter-out dlltest, $(TESTS))
endif
ifeq (-$(CONFIG_arm_eabi)-$(CONFIG_arm_vfp)-,-yes--)
 TESTS := $(filter-out test3 test1b,$(TESTS))
endif
ifeq (,$(filter i386 x86_64,$(ARCH)))
 TESTS := $(filter-out asm-c-connect-test,$(TESTS))
endif
ifeq ($(OS),Windows_NT) # for libbrim_test to find libbrim.dll
 PATH := $(CURDIR)/$(TOP)$(if $(findstring ;,$(PATH)),;,:)$(PATH)
endif
ifdef CONFIG_OSX
LIBS += $(LINK_LIBBRIM)
endif
ifeq ($(ARCH),arm)
# brimtest refers to the alignment of functions, and with thumb mode
# the low bit of code addresses selects the mode, so the "alignment"
# of functions via bit masking comes out as 1.  Just disable thumb.
test.ref: CFLAGS+=-marm
endif
ifeq ($(ARCH)$(CONFIG_WIN32),i386)
# brimtest.c:get_asm_string uses a construct that is checked too strictly
# by GCC in 32bit mode when PIC is enabled.
test.ref: CFLAGS+=-fno-PIC -fno-PIE -Wl,-z,notext
endif
ifeq ($(CC_NAME),msvc)
test.ref abitest : CC = gcc
endif
ifeq ($(TARGETOS),OpenBSD)
dlltest: CFLAGS+=-fno-stack-protector
endif
ifneq (,$(filter FreeBSD NetBSD,$(TARGETOS)))
  # test3 has dlsym problems
  TESTS := $(filter-out test3,$(TESTS))
  TESTS += test1
endif

RUN_BRIM = -run $(TOPSRC)/brim.c $(BRIMFLAGS)
DISAS = objdump -d
ifdef CONFIG_OSX
DUMPBRIM = (set -x; $(BRIM_LOCAL) -vv; otool -L $(BRIM_LOCAL); exit 1)
else
DUMPBRIM = (set -x; $(BRIM_LOCAL) -vv; ldd $(BRIM_LOCAL); exit 1)
endif

all test :
	@echo ------------ version ------------
	@$(BRIM_LOCAL) -v
	@$(MAKE) --no-print-directory -s clean
	@$(MAKE) --no-print-directory -s -r _all
	@echo ------- ALL TESTS PASSED --------

_all : $(TESTS)

hello-exe: ../examples/ex1.c
	@echo ------------ $@ ------------
	$(BRIM) $< -o hello$(EXESUF) && ./hello$(EXESUF) || $(DUMPBRIM)

hello-run: ../examples/ex1.c
	@echo ------------ $@ ------------
	$(BRIM) -run $< || $(DUMPBRIM)

libtes%: libbrim_tes%$(EXESUF)
	@echo ------------ $@ ------------
	./libbrim_tes$*$(EXESUF) $(TOPSRC)/brim.c $(BRIMFLAGS)

libbrim_test$(EXESUF): libbrim_test.c
	$(CC) -o $@ $< $(CFLAGS) $(-LBRIM) $(LIBS)

libbrim_test_mt$(EXESUF): libbrim_test_mt.c
	$(CC) -o $@ $< $(CFLAGS) $(-LBRIM) $(LIBS)

%-dir:
	@echo ------------ $@ ------------
	$(MAKE) -k -C $*

# test.ref - generate using cc
test.ref: brimtest.c
	$(CC) -o brimtest.gcc$(EXESUF) $< $(CFLAGS) -w -O0 -std=gnu99 -fno-omit-frame-pointer
	./brimtest.gcc$(EXESUF) > $@

# auto test
test1 test1b: brimtest.c test.ref
	@echo ------------ $@ ------------
	$(BRIM) $(RUN_BRIM) -w -run $< > test.out1
	@diff -u test.ref test.out1 && echo "$(AUTO_TEST) OK"

# iterated test2 (compile brim then compile brimtest.c !)
test2 test2b: brimtest.c test.ref
	@echo ------------ $@ ------------
	$(BRIM) $(RUN_BRIM) $(RUN_BRIM) -w -run $< > test.out2
	@diff -u test.ref test.out2 && echo "$(AUTO_TEST)2 OK"

# iterated test3 (compile brim then compile brim then compile brimtest.c !)
test3 test3b: brimtest.c test.ref
	@echo ------------ $@ ------------
	$(BRIM) $(RUN_BRIM) $(RUN_BRIM) $(RUN_BRIM) -w -run $< > test.out3
	@diff -u test.ref test.out3 && echo "$(AUTO_TEST)3 OK"

AUTO_TEST = Auto Test
test%b : BRIMFLAGS += -b -bt1
test%b : AUTO_TEST = Auto Bound-Test

# binary output test
test4: brimtest.c test.ref
	@echo ------------ $@ ------------
# object + link output
	$(BRIM) -c -o brimtest3.o $<
	$(BRIM) -o brimtest3 brimtest3.o
	./brimtest3 > test3.out
	@if diff -u test.ref test3.out ; then echo "Object $(AUTO_TEST) OK"; fi
# dynamic output
	$(BRIM) -o brimtest1 $<
	./brimtest1 > test1.out
	@if diff -u test.ref test1.out ; then echo "Dynamic $(AUTO_TEST) OK"; fi
# dynamic output + bound check
	$(BRIM) -b -o brimtest4 $<
	./brimtest4 > test4.out
	@if diff -u test.ref test4.out ; then echo "BCheck $(AUTO_TEST) OK"; fi

test4_static: brimtest.c test.ref
	@echo ------------ $@ ------------
# static output.
	$(BRIM) -static -o brimtest2 $<
	./brimtest2 > test2.out
	@if diff -u test.ref test2.out ; then echo "Static $(AUTO_TEST) OK"; fi

# use brim to create libbrim.so/.dll and the brim(.exe) frontend and run them
dlltest:
	@echo ------------ $@ ------------
	$(BRIM) -DLIBBRIM_AS_DLL $(TOPSRC)/libbrim.c $(LIBS) -shared -o libbrim2$(DLLSUF)
	$(BRIM) -DONE_SOURCE=0 $(TOPSRC)/brim.c libbrim2$(DLLSUF) $(LIBS) -Wl,-rpath=. -o brim2$(EXESUF)
	./brim2$(EXESUF) $(BRIMFLAGS) $(RUN_BRIM) -run $(TOPSRC)/examples/ex1.c
ifeq (,$(filter Darwin WIN32,$(TARGETOS)))
	@echo ------------ $@ with PIC ------------
	$(CC) $(CFLAGS) -fPIC -DLIBBRIM_AS_DLL -c $(TOPSRC)/libbrim.c
	$(BRIM) libbrim.o $(LIBS) -shared -o libbrim2$(DLLSUF)
	$(BRIM) -DONE_SOURCE=0 $(TOPSRC)/brim.c libbrim2$(DLLSUF) $(LIBS) -Wl,-rpath=. -o brim2$(EXESUF)
	./brim2$(EXESUF) $(BRIMFLAGS) $(RUN_BRIM) -run $(TOPSRC)/examples/ex1.c
endif
	@rm brim2$(EXESUF) libbrim2$(DLLSUF)

memtest:
	@echo ------------ $@ ------------
	$(CC) $(CFLAGS) -DMEM_DEBUG=2 $(TOPSRC)/brim.c $(LIBS) -o memtest-brim$(EXESUF)
	./memtest-brim$(EXESUF) $(BRIMFLAGS) $(TOPSRC)/brim.c $(LIBS)
	./memtest-brim$(EXESUF) $(BRIMFLAGS) -run $(TOPSRC)/brim.c $(BRIMFLAGS) -w $(TOPSRC)/tests/brimtest.c
	@echo OK

# memory and bound check auto test
BOUNDS_OK  = 1 4 8 10 14 16
BOUNDS_FAIL= 2 5 6 7 9 11 12 13 15 17 18

btest: boundtest.c
	@echo ------------ $@ ------------
	@for i in $(BOUNDS_OK); do \
	   if $(BRIM) -b -run $< $$i >/dev/null 2>&1 ; then \
	       echo "Test $$i succeeded as expected" ; \
	   else\
	       echo "Failed positive test $$i" ; exit 1 ; \
	   fi ;\
	done ;\
	for i in $(BOUNDS_FAIL); do \
	   if $(BRIM) -b -bt1 -run $< $$i >/dev/null 2>&1 ; then \
	       echo "Failed negative test $$i" ; exit 1 ;\
	   else\
	       echo "Test $$i failed as expected" ; \
	   fi ;\
	done ;\
	echo Bound-Test OK

brimb:
	@echo ------------ $@ ------------
	$(BRIM) -b $(TOPSRC)/brim.c $(BRIMFLAGS) $(LIBS) -o brimb1.exe
	mv brimb1.exe brimb2.exe
	./brimb2.exe -b $(TOPSRC)/brim.c $(BRIMFLAGS) $(LIBS) -o brimb1.exe
	cmp -s brimb1.exe brimb2.exe && echo "Exe Bound-Test OK"


# speed test
speedtest: ex2 ex3
	@echo ------------ $@ ------------
	time ./ex2 1238 2 3 4 10 13 4
	time $(BRIM) -run $(TOPSRC)/examples/ex2.c 1238 2 3 4 10 13 4
	time ./ex3 35
	time $(BRIM) -run $(TOPSRC)/examples/ex3.c 35

weaktest: brimtest.c test.ref
	@echo ------------ $@ ------------
	$(BRIM) -c $< -o weaktest.brim.o
	$(CC) -c $< -o weaktest.gcc.o $(CFLAGS) -w -O0 -std=gnu99 -fno-omit-frame-pointer
	objdump -t weaktest.brim.o | grep ' w ' | sed -e 's/.* \([a-zA-Z0-9_]*\)$$/\1/' | LC_ALL=C sort > weaktest.brim.o.txt
	objdump -t weaktest.gcc.o | grep ' w ' | sed -e 's/.* \([a-zA-Z0-9_]*\)$$/\1/' | LC_ALL=C sort > weaktest.gcc.o.txt
	diff weaktest.gcc.o.txt weaktest.brim.o.txt && echo "Weak Auto Test OK"

ex%: $(TOPSRC)/examples/ex%.c
	$(CC) -o $@ $< $(CFLAGS)

# tiny assembler testing
asmtest.ref: asmtest.S
	$(CC) -Wa,-W -Wa,-mx86-used-note=no -o asmtest.ref.o -c asmtest.S
	objdump -D asmtest.ref.o > asmtest.ref

ifeq ($(ARCH),arm)
asmtest asmtest2:
	BRIM="${BRIM}" ./arm-asm-testsuite.sh
else
asmtest asmtest2: asmtest.ref
	@echo ------------ $@ ------------
	$(BRIM) $(MAYBE_RUN_BRIM) -c asmtest.S
	objdump -D asmtest.o > asmtest.out
	@if diff -u --ignore-matching-lines="file format" asmtest.ref asmtest.out ; then echo "ASM Auto Test OK"; fi
endif

# test assembler with brim compiled by itself
asmtest2: MAYBE_RUN_BRIM = $(RUN_BRIM)

# Check that code generated by libbrim is binary compatible with
# that generated by CC
abitest-cc.exe: abitest.c
	$(CC) -o $@ $^ $(CFLAGS) $(-LBRIM) $(LIBS) -w

abitest-brim.exe: abitest.c libbrim.c
	$(BRIM) -o $@ $^ $(LIBS)

abitest-% : abitest-%.exe
	@echo ------------ $@ ------------
	./$< $(BRIMFLAGS)

abitest: abitest-cc
ifneq (-$(CONFIG_arm_eabi)-$(CONFIG_arm_vfp)-,-yes--)
abitest: abitest-brim
endif

vla_test$(EXESUF): vla_test.c
	$(BRIM) -o $@ $^

vla_test-run: vla_test$(EXESUF)
	@echo ------------ $@ ------------
	./vla_test$(EXESUF)

.PHONY: abitest vla_test brimb

asm-c-connect$(EXESUF): asm-c-connect-1.c asm-c-connect-2.c
	$(BRIM) -o $@ $^

asm-c-connect-%.o: asm-c-connect-%.c
	$(BRIM) -c -o $@ $<

asm-c-connect-sep$(EXESUF): asm-c-connect-1.o asm-c-connect-2.o
	$(BRIM) -o $@ $^

asm-c-connect-test: asm-c-connect$(EXESUF) asm-c-connect-sep$(EXESUF)
	@echo ------------ $@ ------------
	./asm-c-connect$(EXESUF) > asm-c-connect.out1 && cat asm-c-connect.out1
	./asm-c-connect-sep$(EXESUF) > asm-c-connect.out2 && cat asm-c-connect.out2
	@diff -u asm-c-connect.out1 asm-c-connect.out2 || (echo "error"; exit 1)

# quick sanity check for cross-compilers
cross-test : brimtest.c examples/ex3.c
	@echo ------------ $@ ------------
	$(foreach T,$(CROSS-TGTS),$(call CROSS-COMPILE,$T))

CROSS-TGTS = \
 i386 \
 i386-win32 \
 i386-OpenBSD \
 x86_64 \
 x86_64-win32 \
 x86_64-osx \
 x86_64-FreeBSD \
 x86_64-NetBSD \
 x86_64-OpenBSD \
 arm-fpa \
 arm-eabihf \
 arm-NetBSD \
 arm-wince \
 arm64 \
 arm64-win32 \
 arm64-osx \
 arm64-FreeBSD \
 arm64-NetBSD \
 arm64-OpenBSD \
 riscv64 \
 c67

define CROSS-COMPILE
 @echo " . $(1)"
 $(BRIM) $(DEF-$1) -DBRIM_CROSS_TEST -run $(TOPSRC)/brim.c \
    -c $(if $(findstring c67,$1),$(filter %/ex3.c,$^),$<) -w $(BRIMFLAGS)

endef

# targets for development
%.bin: %.c brim
	$(BRIM) -g -o $@ $<
	$(DISAS) $@

instr: instr.o
	objdump -d instr.o

instr.o: instr.S
	$(CC) -o $@ -c $< -O2 -Wall -g

cache: brim_g
	cachegrind ./brim_g -o /tmp/linpack -lm bench/linpack.c
	vg_annotate brim.c > /tmp/linpack.cache.log

# clean
clean:
	rm -f *~ *.o *.a *.bin *.i *.ref *.out *.out? *.out?b *.cc *.gcc
	rm -f *-cc *-gcc *-brim *.exe hello libbrim_test vla_test brimtest[1234]
	rm -f asm-c-connect asm-c-connect-sep
	rm -f ex? brim_g weaktest.*.txt *.def *.pdb *.obj libbrim_test_mt
	@$(MAKE) -C tests2 $@
	@$(MAKE) -C pp $@

