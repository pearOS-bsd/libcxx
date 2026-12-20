#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
# Guest side: run every group of cxxtest against Apple's libc++ (as is) and against ours (DYLD_LIBRARY_PATH=OURS, libc++ / libc++abi / libunwind dylibs in it); compare.
#   sh run.sh CXXTEST OURS
T=$1; O=$2
for g in containers streams locales fs threads chrono regex misc exceptions; do
	timeout 60 $T $g > /tmp/cxx-apple-$g.txt 2>&1; a=$?
	DYLD_PRINT_LIBRARIES=1 DYLD_LIBRARY_PATH=$O timeout 60 $T $g > /tmp/cxx-ours-$g.txt 2>&1; b=$?
	ld=$(grep -c "$O/libc++.1.dylib" /tmp/cxx-ours-$g.txt)
	echo "$g apple=$a ours=$b ours-libc++-loaded=$ld"
done
