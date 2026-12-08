set(T ${S}/tests)
set(T2 ${T}/tests2)
set(PP ${T}/pp)
set(BRIMFLAGS "-B${B} -I${S}/include -I${S} -I${B}")
set(BRIM "${BRIM_TEST_WRAPPER} ${B}/brim${CMAKE_EXECUTABLE_SUFFIX} ${BRIMFLAGS}")
set(RUN_BRIM "-run ${S}/brim.c ${BRIMFLAGS}")
set(DLL ${CMAKE_SHARED_LIBRARY_SUFFIX})
string(REGEX REPLACE "(^| )-[gO][^ ]*" "" cflags "${CMAKE_C_FLAGS}")
set(CC "${CMAKE_C_COMPILER} ${cflags} -I${S} -I${B}")
set(LIBS "-lm -lpthread")
if(CMAKE_DL_LIBS)
  string(APPEND LIBS " -l${CMAKE_DL_LIBS}")
endif()
set(x86 OFF)
if(ARCH MATCHES "^(i386|x86_64)$")
  set(x86 ON)
endif()
set(bt_filter [=[-e 's|[0-9A-Fa-fx]\{5,\}|........|g' -e 's|0x[0-9A-Fa-f]\{1,\}|0x?|g']=])

function(brim_test name script)
  if(BRIM_STATIC AND script MATCHES "-run |-dt |libbrim\\.a")
    return()
  endif()
  set(dir ${B}/tests/${name})
  file(MAKE_DIRECTORY ${dir})
  add_test(NAME ${name} COMMAND sh -c "${script}" WORKING_DIRECTORY ${dir})
  if(ARGN)
    set_tests_properties(${name} PROPERTIES ${ARGN})
  endif()
endfunction()

function(brim_expect name expect diff cmd filter)
  brim_test(${name} "( ${cmd} ) 2>&1 | sed -e 's,${src}/,,g' ${filter} > out
[ -z \"$BRIM_UPDATE\" ] || cp out ${expect}
diff ${diff} ${expect} out")
endfunction()

set(ref "${CC} -o brimtest.gcc ${T}/brimtest.c -w -O0 -std=gnu99 -fno-omit-frame-pointer")
if(ARCH STREQUAL arm)
  string(APPEND ref " -marm")
elseif(ARCH STREQUAL i386)
  string(APPEND ref " -fno-PIC -fno-PIE -Wl,-z,notext")
endif()
brim_test(test.ref "${ref} && ./brimtest.gcc > ../brimtest.ref" FIXTURES_SETUP ref)

brim_test(hello-exe "${BRIM} ${S}/examples/ex1.c -o hello && ./hello")
brim_test(hello-run "${BRIM} -run ${S}/examples/ex1.c")
brim_test(libtest "${CC} -o libbrim_test ${T}/libbrim_test.c ${B}/libbrim.a ${LIBS} && ./libbrim_test ${S}/brim.c ${BRIMFLAGS}")
if(BRIM_BACKTRACE)
  brim_test(libtest_mt "${CC} -o libbrim_test_mt ${T}/libbrim_test_mt.c ${B}/libbrim.a ${LIBS} && ./libbrim_test_mt ${S}/brim.c ${BRIMFLAGS}")
endif()
brim_test(test3 "${BRIM} ${RUN_BRIM} ${RUN_BRIM} ${RUN_BRIM} -w -run ${T}/brimtest.c > out && diff -u ../brimtest.ref out"
  FIXTURES_REQUIRED ref)
brim_test(abitest-cc "${CC} -o abitest-cc ${T}/abitest.c ${B}/libbrim.a ${LIBS} -w && ./abitest-cc ${BRIMFLAGS}")
brim_test(abitest-brim "${BRIM} -o abitest-brim ${T}/abitest.c ${S}/libbrim.c ${LIBS} && ./abitest-brim ${BRIMFLAGS}")
if(x86)
  brim_test(asm-c-connect "set -e
${BRIM} -o one ${T}/asm-c-connect-1.c ${T}/asm-c-connect-2.c
${BRIM} -c -o 1.o ${T}/asm-c-connect-1.c
${BRIM} -c -o 2.o ${T}/asm-c-connect-2.c
${BRIM} -o sep 1.o 2.o
./one > out1
./sep > out2
diff -u out1 out2")
endif()
brim_test(vla_test "${BRIM} -o vla_test ${T}/vla_test.c && ./vla_test")
brim_test(memtest "set -e
${CC} -DMEM_DEBUG=2 ${S}/brim.c ${LIBS} -o memtest-brim
./memtest-brim ${BRIMFLAGS} ${S}/brim.c ${LIBS}
./memtest-brim ${BRIMFLAGS} -run ${S}/brim.c ${BRIMFLAGS} -w ${T}/brimtest.c")
set(dll "${BRIM} -DONE_SOURCE=0 ${S}/brim.c libbrim2${DLL} ${LIBS} -Wl,-rpath=. -o brim2
./brim2 ${BRIMFLAGS} ${RUN_BRIM} -run ${S}/examples/ex1.c")
set(dlltest "set -e
${BRIM} -DLIBBRIM_AS_DLL ${S}/libbrim.c ${LIBS} -shared -o libbrim2${DLL}
${dll}")
if(NOT TARGETOS STREQUAL Darwin)
  string(APPEND dlltest "
${CC} -fPIC -DLIBBRIM_AS_DLL -c ${S}/libbrim.c
${BRIM} libbrim.o ${LIBS} -shared -o libbrim2${DLL}
${dll}")
endif()
brim_test(dlltest "${dlltest}")

if(BRIM_BACKTRACE AND BRIM_BCHECK)
  brim_test(btest "for i in 1 4 8 10 14 16
do
  ${BRIM} -b -run ${T}/boundtest.c $i > /dev/null 2>&1 || { echo \"Failed positive test $i\"
    exit 1
  }
done
for i in 2 5 6 7 9 11 12 13 15 17 18
do
  ! ${BRIM} -b -bt1 -run ${T}/boundtest.c $i > /dev/null 2>&1 || { echo \"Failed negative test $i\"
    exit 1
  }
done")
  set(bflags "${BRIMFLAGS} -b -bt1")
  brim_test(test1b "${B}/brim ${bflags} -run ${S}/brim.c ${bflags} -w -run ${T}/brimtest.c > out && diff -u ../brimtest.ref out"
    FIXTURES_REQUIRED ref)
  brim_test(brimb "set -e
${BRIM} -b ${S}/brim.c ${BRIMFLAGS} ${LIBS} -o brimb1
mv brimb1 brimb2
./brimb2 -b ${S}/brim.c ${BRIMFLAGS} ${LIBS} -o brimb1
cmp brimb1 brimb2")
endif()

foreach(t i386 i386-win32 i386-OpenBSD x86_64 x86_64-win32 x86_64-osx x86_64-FreeBSD x86_64-NetBSD
    x86_64-OpenBSD arm arm-NetBSD arm-wince arm64 arm64-win32 arm64-osx arm64-FreeBSD arm64-NetBSD
    arm64-OpenBSD aarch64 rpi4 riscv64 c67)
  brim_defs(defs ${t})
  list(JOIN defs " " defs)
  set(file ${T}/brimtest.c)
  if(t STREQUAL c67)
    set(file ${S}/examples/ex3.c)
  endif()
  brim_test(cross-test.${t} "${BRIM} ${defs} -DBRIM_CROSS_TEST -run ${S}/brim.c -c ${file} -w ${BRIMFLAGS}")
endforeach()

file(GLOB pp RELATIVE ${PP} ${PP}/*.c ${PP}/*.S)
set(src ${PP})
foreach(f ${pp})
  string(REGEX REPLACE "\\.[cS]$" "" name ${f})
  set(diff -Nub)
  if(name STREQUAL 02)
    string(APPEND diff " -w")
  elseif(name STREQUAL 16)
    string(APPEND diff " -B")
  endif()
  brim_expect(pp.${name} ${PP}/${name}.expect "${diff}" "${BRIM} -E -P ${PP}/${f}" "")
endforeach()

macro(t2 what value)
  foreach(n ${ARGN})
    string(APPEND t2_${what}_${n} " ${value}")
  endforeach()
endmacro()

t2(SKIP 1 34_array_assignment)
if(NOT ARCH STREQUAL i386)
  t2(SKIP 1 98_al_ax_extend 99_fastcall)
endif()
if(NOT x86)
  t2(SKIP 1 85_asm-outside-function 127_asm_goto)
endif()
if(NOT BRIM_BACKTRACE)
  t2(SKIP 1 113_btdll)
endif()
if(NOT BRIM_BACKTRACE OR NOT BRIM_BCHECK)
  t2(SKIP 1 112_backtrace 114_bound_signal 115_bound_setjmp 116_bound_setjmp2 117_builtins
    126_bound_global 132_bound_test)
else()
  t2(FLAGS -b 121_struct_return 122_vla_reuse)
endif()
if(ARCH MATCHES "^(i386|arm)$")
  t2(SKIP 1 95_bitfields 95_bitfields_ms)
endif()
if(TARGETOS MATCHES "BSD|DragonFly")
  t2(SKIP 1 106_versym 114_bound_signal 116_bound_setjmp2 144_tls 146_tls_extern)
endif()
if(TARGETOS STREQUAL Darwin)
  t2(SKIP 1 144_tls 146_tls_extern 148_linker_symbols)
endif()
if(BRIM_PIE)
  t2(SKIP 1 148_linker_symbols)
endif()
if(ARCH STREQUAL arm)
  t2(SKIP 1 144_tls 146_tls_extern)
endif()
if(NOT ARCH STREQUAL arm64)
  t2(SKIP 1 138_arm64_encoding 139_arm64_errors 140_arm64_extasm)
endif()
if(NOT ARCH STREQUAL riscv64)
  t2(SKIP 1 141_riscv_asm)
endif()
t2(SKIP 1 145_winarm64_interlocked)

t2(ARGS "arg1 arg2 arg3 arg4 arg5" 31_args)
string(CONCAT t2_ARGS_46_grep [=[ '[^* ]*[:a:d: ]+\:\*-/: $' ]=] ${T2}/46_grep.c)
t2(NORUN 1 42_function_pointer 106_versym 108_constructor 114_bound_signal 120_alias 126_bound_global 144_tls)
t2(FLAGS -fdollars-in-identifiers 76_dollars_in_identifiers)
t2(FLAGS -lm 22_floating_point 24_math_library)
t2(FLAGS "-Wno-error=incompatible-pointer-types -Wno-error=implicit-int" 60_errors_and_warnings)
t2(FLAGS -Wno-error=int-conversion 96_nodata_wanted)
t2(FLAGS -Wno-error=implicit-int 102_alignas)
t2(FLAGS "-Wno-error=int-conversion -Wno-error=incompatible-pointer-types" 125_atomic_misc)
t2(FLAGS -dt 60_errors_and_warnings 96_nodata_wanted 112_backtrace 125_atomic_misc 128_run_atexit
  139_arm64_errors 158_const_member_assignment 159_bounds_errors 162_memory_errors 163_defer_errors
  165_or_errors 168_slice_errors 169_type_errors 171_foreach_errors 172_format_errors 176_const_errors
  178_print_errors 180_switch_errors)
t2(FLAGS -Wno-format 27_sizeof 28_strings 35_sizeof 60_errors_and_warnings 90_struct-init 95_bitfields
  95_bitfields_ms 96_nodata_wanted 144_tls)
t2(FLAGS "-ffallthrough -Wno-format" 46_grep)
t2(FLAGS "-Wall -Werror" 156_typeof_unqual)
t2(FLAGS ${T2}/104+_inline.c 104_inline)
t2(FLAGS ${T2}/120+_alias.c 120_alias)
t2(FLAGS -pthread 106_versym 124_atomic_counter 144_tls)
t2(FLAGS -b 112_backtrace 114_bound_signal 115_bound_setjmp 116_bound_setjmp2 126_bound_global
  132_bound_test)
foreach(n 112_backtrace 113_btdll 126_bound_global)
  set(t2_FILTER_${n} "${bt_filter}")
endforeach()

set(t2_CMD_113_btdll "${BRIM} -bt ${T2}/113_btdll.c -shared -D DLL=1 -o a1${DLL} && \
${BRIM} -bt ${T2}/113_btdll.c -shared -D DLL=2 -o a2${DLL} && \
${BRIM} -bt ${T2}/113_btdll.c a1${DLL} a2${DLL} -Wl,-rpath=. -o 113_btdll.exe && ./113_btdll.exe")
set(t2_CMD_117_builtins "${BRIM} -run ${T2}/117_builtins.c && ${BRIM} -b -run ${T2}/117_builtins.c")
set(t2_CMD_146_tls_extern "${BRIM} -c ${T2}/146_tls_extern.c -o main.o && \
${BRIM} -c ${T2}/146_tls_extern.c -DDEFS -o defs.o && \
${CC} -no-pie -Wl,-z,noexecstack main.o defs.o -o 146_tls_extern.exe && ./146_tls_extern.exe")
set(t2_CMD_148_linker_symbols "for T in 1 2 3 4 5 6
do
  echo
  echo \"--- TEST $T ---\"
  F=148-$T
  ${BRIM} ${T2}/148_linker_symbols.c -DTEST=$T+100 -c -fcommon -o $F.o && \
  ${BRIM} ${T2}/148_linker_symbols.c -DTEST=$T+200 -shared -o $F.so -fPIC && \
  ${BRIM} ${T2}/148_linker_symbols.c -DTEST=$T -Wl,-rpath=. -o $F.exe $F.o $F.so -no-pie && \
  ./$F.exe
done")

file(GLOB tests2 RELATIVE ${T2} ${T2}/[0-9]*_*.c)
list(FILTER tests2 EXCLUDE REGEX "\\+")
set(src ${T2})
foreach(f ${tests2})
  string(REGEX REPLACE "\\.c$" "" name ${f})
  if(t2_SKIP_${name})
    continue()
  endif()
  set(flags "${t2_FLAGS_${name}}")
  set(args "${t2_ARGS_${name}}")
  if(DEFINED t2_CMD_${name})
    set(cmd "${t2_CMD_${name}}")
  elseif(t2_NORUN_${name} OR BRIM_STATIC)
    set(cmd "${BRIM}${flags} ${T2}/${f} -o ${name}.exe && ./${name}.exe${args}")
  else()
    set(cmd "${BRIM}${flags} -run ${T2}/${f}${args}")
  endif()
  set(expect ${T2}/${name}.expect)
  if(EXISTS ${T2}/${name}.${bits}.expect)
    set(expect ${T2}/${name}.${bits}.expect)
  endif()
  brim_expect(tests2.${name} ${expect} -Nbu "${cmd}" "${t2_FILTER_${name}}")
endforeach()
