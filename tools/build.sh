#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause (our script; the sources it compiles are LLVM's libunwind, libc++abi and libc++, Apache-2.0 with LLVM exceptions)
# /usr/lib/system/libunwind.dylib, /usr/lib/libc++abi.dylib and /usr/lib/libc++.1.dylib as Mach-O on FreeBSD, with no file of Apple's binaries:
#   sh tools/build.sh LLVMDIR HDRS OUT
#   LLVMDIR: a checkout of github.com/llvm/llvm-project with libcxx, libcxxabi, libunwind (sparse: include and src) and libc (the shared headers charconv uses); same release as the compiler
#   HDRS:    the work directory of pearOS-bsd/dyld tools/sdk/build-dyld.sh (open header tree of the C library, libcxx-cfg/__config_site)
#   OUT:     a root directory that must already hold usr/lib/libSystem.B.dylib (libsystem/tools/build.sh); gets the three dylibs
# Layout as Apple's: libc++.1 re-exports libc++abi, libc++abi re-exports libunwind (a client that links -lc++ gets all three).
HERE=$(cd "$(dirname "$0")/.." && pwd)
L=$(cd "$1" && pwd) || exit 1; W=$(cd "$2" && pwd) || exit 1; mkdir -p "$3"; OUT=$(cd "$3" && pwd)
[ -n "$OUT" ] || { echo "usage: $0 LLVMDIR HDRS OUT"; exit 1; }
CC=${CC:-/usr/local/llvm21/bin/clang}; CXX=${CXX:-/usr/local/llvm21/bin/clang++}; LD=${LD64:-/usr/local/llvm21/bin/ld64.lld}
RES=$($CC --print-resource-dir)/include; I=$W/dyld-sdk/usr/include; C=$W/libcxx-cfg
B=$OUT/obj-cxx; rm -rf $B; mkdir -p $B/unwind $B/abi $B/cxx $OUT/usr/lib/system
SYS="--target=x86_64-apple-macosx14.0 -nostdinc -nostdinc++ -isystem $RES -isystem $I -DDYLD_EXCLAVEKIT_UNAVAILABLE= -DDYLD_DRIVERKIT_UNAVAILABLE= -DXNU_PLATFORM_MacOSX -D__DARWIN_UNIX03=1 -D__DARWIN_64_BIT_INO_T=1 -D__DARWIN_VERS_1050=1 -D__DARWIN_ONLY_UNIX_CONFORMANCE=1 -D__DARWIN_ONLY_64_BIT_INO_T=1 -D__DARWIN_ONLY_VERS_1050=1 -fPIC -O2 -g0 -w"
JOBS=${JOBS:-$(sysctl -n hw.ncpu)}
cc1() {	# compiler flags, then files; one object per file, in parallel
	d=$1; fl=$2; shift 2
	cat > $B/$d/cc.sh <<CC1
o=$B/$d/\$(echo \$1 | sed "s|^$L/||; s|/|_|g").o
case \$1 in *.c) $CC $fl $SYS -std=gnu11 -c \$1 -o \$o ;; *.S) $CC $fl $SYS -x assembler-with-cpp -c \$1 -o \$o ;; *) $CXX $fl $SYS -std=c++23 -c \$1 -o \$o ;; esac 2>\$o.err && rm \$o.err
CC1
	for f in "$@"; do echo "$f"; done | xargs -n 1 -P $JOBS sh $B/$d/cc.sh
	n=$(ls $B/$d/*.err 2>/dev/null | wc -l | tr -d ' '); echo "$d: $(ls $B/$d/*.o 2>/dev/null | wc -l | tr -d ' ') objects, $n failed"
	[ "$n" = 0 ] || { for e in $B/$d/*.err; do echo "== $e"; head -8 $e; done; return 1; }
}
VER="-compatibility_version 1 -current_version 1900"
LINK="$LD -syslibroot $OUT -arch x86_64 -platform_version macos 14.0 14.0 -dylib --error-limit=0 $VER"

# libunwind
UF="-I$L/libunwind/include -I$L/libunwind/src -D_LIBUNWIND_IS_NATIVE_ONLY -D_LIBUNWIND_USE_DLADDR=0 -fno-exceptions -fno-rtti -funwind-tables -isystem $L/libcxx/include -isystem $C"
cc1 unwind "$UF" $L/libunwind/src/libunwind.cpp $L/libunwind/src/Unwind-sjlj.c $L/libunwind/src/UnwindLevel1.c $L/libunwind/src/UnwindLevel1-gcc-ext.c $L/libunwind/src/UnwindRegistersRestore.S $L/libunwind/src/UnwindRegistersSave.S $HERE/compat/unw-resume.cpp || exit 1
$LINK -install_name /usr/lib/system/libunwind.dylib -o $OUT/usr/lib/system/libunwind.dylib $B/unwind/*.o $OUT/usr/lib/libSystem.B.dylib || exit 1

# libc++abi
AF="-isystem $L/libcxx/include -isystem $C -I$L/libcxxabi/include -I$L/libcxxabi/src -I$L/libcxx/src -I$L/libunwind/include -D_LIBCXXABI_BUILDING_LIBRARY -DLIBCXXABI_USE_LLVM_UNWINDER -D_LIBCPP_BUILDING_LIBRARY -D_LIBCPP_DISABLE_EXTERN_TEMPLATE"
AS=$(ls $L/libcxxabi/src/*.cpp | grep -v -E "cxa_noexception|cxa_thread_atexit" ; ls $L/libcxxabi/src/vendor/llvm/*.cpp 2>/dev/null; ls $L/libcxxabi/src/vendor/apple/*.cpp 2>/dev/null; echo $HERE/compat/typed-new.cpp)
cc1 abi "$AF" $AS || exit 1
$LINK -install_name /usr/lib/libc++abi.dylib -o $OUT/usr/lib/libc++abi.dylib $B/abi/*.o -reexport_library $OUT/usr/lib/system/libunwind.dylib $OUT/usr/lib/libSystem.B.dylib || exit 1

# libc++
XF="-I$L/libcxx/src/filesystem -isystem $L/libcxx/include -isystem $C -I$L/libcxxabi/include -I$L/libcxx/src -I$L/libcxx/src/include -I$L/libunwind/include -I$L/libc -D_LIBCPP_BUILDING_LIBRARY -DLIBCXX_BUILDING_LIBCXXABI -D_LIBCPP_LINK_PTHREAD_LIB"
# std::filesystem::copy_file: libc++ takes copyfile(3) on __APPLE__; libcopyfile needs ACLs and membership first (libsystem_c leaves those out), so the build uses libc++'s own
# fstream fallback: a copy of operations.cpp with that one #elif switched off (the source stays pristine)
mkdir -p $B/gen; sed 's/^#elif defined(__APPLE__) || __has_include(<copyfile.h>)/#elif 0/' $L/libcxx/src/filesystem/operations.cpp > $B/gen/operations.cpp
XS=$(cd $L/libcxx/src && ls *.cpp filesystem/*.cpp ryu/*.cpp | grep -v -E "^(support|include)|filesystem/operations.cpp" | sed "s|^|$L/libcxx/src/|"; echo $B/gen/operations.cpp; echo $HERE/compat/hardening.cpp)
cc1 cxx "$XF" $XS || exit 1
# no copyfile.h on the include path: std::filesystem::copy_file takes libc++'s own fstream fallback (Apple's build uses copyfile(3))
GAPS=""
$LINK $GAPS -install_name /usr/lib/libc++.1.dylib -o $OUT/usr/lib/libc++.1.dylib $B/cxx/*.o -reexport_library $OUT/usr/lib/libc++abi.dylib $OUT/usr/lib/libSystem.B.dylib || exit 1
ln -sf libc++.1.dylib $OUT/usr/lib/libc++.dylib
N=${NM:-/usr/local/llvm21/bin/llvm-nm}
for l in system/libunwind libc++abi libc++.1; do echo "$l: $($N -gU $OUT/usr/lib/$l.dylib | wc -l | tr -d ' ') exports"; done
