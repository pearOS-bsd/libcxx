#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
# Builds test/cxxtest.cpp as a Mach-O x86_64 program on FreeBSD against LLVM's libc++ headers; it binds to /usr/lib/libc++.1.dylib by install name.
#   LDFLAGS="-flat_namespace -undefined suppress" binds names at run time in any loaded image, so the same program runs against Apple's dylibs (Apple's libc++abi does not re-export libunwind, ours does) and ours.
#   sh test/build-test.sh LLVMDIR HDRS ROOT OUT      ROOT: root with usr/lib/libc++.1.dylib (+libSystem) to link against (ours, from tools/build.sh)
L=$(cd "$1" && pwd); W=$(cd "$2" && pwd); R=$(cd "$3" && pwd); OUT=$4; HERE=$(cd "$(dirname "$0")" && pwd)
CXX=${CXX:-/usr/local/llvm21/bin/clang++}; LD=${LD64:-/usr/local/llvm21/bin/ld64.lld}; CC=${CC:-/usr/local/llvm21/bin/clang}
RES=$($CC --print-resource-dir)/include
$CXX --target=x86_64-apple-macosx14.0 -std=c++23 -nostdinc -nostdinc++ -isystem $L/libcxx/include -isystem $W/libcxx-cfg -isystem $L/libcxxabi/include -isystem $RES -isystem $W/dyld-sdk/usr/include \
  -D__DARWIN_UNIX03=1 -D__DARWIN_64_BIT_INO_T=1 -D__DARWIN_VERS_1050=1 -D__DARWIN_ONLY_UNIX_CONFORMANCE=1 -D__DARWIN_ONLY_64_BIT_INO_T=1 -D__DARWIN_ONLY_VERS_1050=1 \
  -O1 -w -c $HERE/cxxtest.cpp -o $OUT.o || exit 1
$LD -syslibroot $R -arch x86_64 -platform_version macos 14.0 14.0 $LDFLAGS -o $OUT $OUT.o $R/usr/lib/libc++.1.dylib $R/usr/lib/libSystem.B.dylib
