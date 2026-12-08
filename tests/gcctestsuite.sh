#!/bin/sh

if [ -z "$TESTSUITE_PATH" ]
then
  if [ -d "$HOME/gcc/gcc-3.2/gcc/testsuite/gcc.c-torture" ]
  then
    TESTSUITE_PATH="$HOME/gcc/gcc-3.2/gcc/testsuite/gcc.c-torture"
  fi
fi

if [ -z "$TESTSUITE_PATH" ]
then
  echo "gcc testsuite not found."
  echo "define TESTSUITE_PATH to point to the gcc.c-torture directory"
  exit 1
fi

if [ -z "$BRIM_SOURCE_PATH" ]
then
  if [ -f "include/brimdefs.h" ]
  then
    BRIM_SOURCE_PATH="."
  elif [ -f "../include/brimdefs.h" ]
  then
    BRIM_SOURCE_PATH=".."
  elif [ -f "../tinycc/include/brimdefs.h" ]
  then
    BRIM_SOURCE_PATH="../tinycc"
  fi
fi

if [ -z "$RUNTIME_DIR" ]
then
   RUNTIME_DIR=$XDG_RUNTIME_DIR
fi
if [ -z "$RUNTIME_DIR" ]
then
  RUNTIME_DIR="/tmp"
fi

if [ -z "$CC" ]
then
  if [ -z "$BRIM_SOURCE_PATH" ]
  then
      echo "brim not found."
      echo "define BRIM_SOURCE_PATH to point to the brim source path"
      exit 1
  fi

  BRIM="./brim -B. -I$BRIM_SOURCE_PATH/ -I$BRIM_SOURCE_PATH/include -DNO_TRAMPOLINES"
else
  BRIM="$CC -O1 -Wno-implicit-int $CFLAGS"
fi

rm -f brim.sum brim.fail
nb_ok="0"
nb_skipped="0"
nb_failed="0"
nb_exe_failed="0"

# skip some failed tests not implemented in brim
# builtin: gcc "__builtins_*"
# ieee: gcc "__builtins_*" in the ieee directory
# complex: C99 "_Complex" and gcc "__complex__"
# misc: stdc features, other arch, gcc extensions (example: gnu_inline in c89)
#

old_pwd="`pwd`"
cd "$TESTSUITE_PATH"

skip_builtin="`grep '_builtin_'  compile/*.c  execute/*.c  execute/ieee/*.c | cut -d ':' -f1 | cut -d '/' -f2 |  sort -u `"
skip_ieee="`grep '_builtin_'   execute/ieee/*.c | cut -d ':' -f1 | cut -d '/' -f3 |  sort -u `"
skip_complex="`grep -i '_Complex'  compile/*.c  execute/*.c  execute/ieee/*.c | cut -d ':' -f1 | cut -d '/' -f2 |  sort -u `"
skip_int128="`grep -Eiw '__int128_t|__uint128_t'  compile/*.c  execute/*.c  execute/ieee/*.c | cut -d ':' -f1 | cut -d '/' -f2 |  sort -u `"
skip_vector="`grep -Eiw 'vector|vector_size|__vector_size__'  compile/*.c  execute/*.c  execute/ieee/*.c | cut -d ':' -f1 | cut -d '/' -f2 |  sort -u `"
skip_misc="20000120-2.c mipscop-1.c mipscop-2.c mipscop-3.c mipscop-4.c
   fp-cmp-4f.c fp-cmp-4l.c fp-cmp-8f.c fp-cmp-8l.c pr38016.c "

cd "$old_pwd"

for src in $TESTSUITE_PATH/compile/*.c ; do
  echo $BRIM -o $RUNTIME_DIR/tst.o -c $src
  if $BRIM -o $RUNTIME_DIR/tst.o -c $src 2>&1 | grep 'cannot use local functions' >/dev/null 2>&1
  then
    result="SKIP"
    nb_skipped=$(( $nb_skipped + 1 ))
  else
    $BRIM -o $RUNTIME_DIR/tst.o -c $src >> brim.fail 2>&1
    if [ "$?" = "0" ] ; then
      result="PASS"
      nb_ok=$(( $nb_ok + 1 ))
    else
      base=`basename "$src"`
      skip_me="`echo  $skip_builtin $skip_ieee $skip_complex $skip_int128 $skip_misc $skip_vector | grep -w $base`"

      if [ -n "$skip_me" ]
      then
        result="SKIP"
        nb_skipped=$(( $nb_skipped + 1 ))
      else
        result="FAIL"
        nb_failed=$(( $nb_failed + 1 ))
      fi
    fi
  fi
  echo "$result: $src"  >> brim.sum
done

if [ -f "$RUNTIME_DIR/tst.o" ]
then
    rm -f "$RUNTIME_DIR/tst.o"
fi

for src in $TESTSUITE_PATH/execute/*.c  $TESTSUITE_PATH/execute/ieee/*.c ; do
  echo $BRIM $src -o $RUNTIME_DIR/tst -lm
  if $BRIM $src -o $RUNTIME_DIR/tst -lm 2>&1 | grep 'cannot use local functions' >/dev/null 2>&1
  then
    result="SKIP"
    nb_skipped=$(( $nb_skipped + 1 ))
  else
    $BRIM $src -o $RUNTIME_DIR/tst -lm >> brim.fail 2>&1
    if [ "$?" = "0" ] ; then
      if $RUNTIME_DIR/tst >> brim.fail 2>&1
      then
        result="PASS"
        nb_ok=$(( $nb_ok + 1 ))
      else
        result="FAILEXE"
        nb_exe_failed=$(( $nb_exe_failed + 1 ))
      fi
    else
      base=`basename "$src"`
      skip_me="`echo $skip_builtin $skip_ieee $skip_complex $skip_int128 $skip_misc $skip_vector | grep -w $base`"

      if [ -n "$skip_me" ]
      then
        result="SKIP"
        nb_skipped=$(( $nb_skipped + 1 ))
      else
        result="FAIL"
        nb_failed=$(( $nb_failed + 1 ))
      fi
    fi
  fi
  echo "$result: $src"  >> brim.sum
done

if [ -f "$RUNTIME_DIR/tst.o" ]
then
    rm -f "$RUNTIME_DIR/tst.o"
fi
if [ -f "$RUNTIME_DIR/tst" ]
then
    rm -f "$RUNTIME_DIR/tst"
fi

echo "$nb_ok test(s) ok." >> brim.sum
echo "$nb_ok test(s) ok."
echo "$nb_skipped test(s) skipped." >> brim.sum
echo "$nb_skipped test(s) skipped."
echo "$nb_failed test(s) failed." >> brim.sum
echo "$nb_failed test(s) failed."
echo "$nb_exe_failed test(s) exe failed." >> brim.sum
echo "$nb_exe_failed test(s) exe failed."
