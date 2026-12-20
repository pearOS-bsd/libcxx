# libcxx

The C++ runtime of the system layer: `/usr/lib/system/libunwind.dylib`, `/usr/lib/libc++abi.dylib` and `/usr/lib/libc++.1.dylib` (with the link `libc++.dylib`), as Mach-O x86_64 dylibs, built on FreeBSD from LLVM's sources with `clang` and `ld64.lld`.  No file of Apple's is used.

**Status (2026-12-15):** builds and loads under `darwinator` with `kern.darwinator.use_cache=0` (libobjc, libdispatch and libxpc of pearOS load on top of it; see `docs/development/NO-MAC-M2.md` in pearOS-bsd/docs).  Layout: `libc++.1` re-exports `libc++abi`, which re-exports `libunwind` (Apple's libc++.1 and libc++abi re-export nothing: libunwind comes through `libSystem`, and the SDK's .tbd files carry the link-time re-exports; clients that bind names at link time still find every name, see test/ and docs/development/LIBCXX.md).

    sh tools/build.sh LLVMDIR HDRS OUT

* `LLVMDIR`: a checkout of github.com/llvm/llvm-project (same release as the compiler, 21) with `libcxx`, `libcxxabi`, `libunwind` (include and src), `libc` (the shared headers that `charconv` includes) and `compiler-rt/lib/builtins` (for libsystem's `tools/compiler-rt.sh`).  Not stored here: the sources are fetched by the build, like dyld's.
* `HDRS`: the work directory of `pearOS-bsd/dyld` `tools/sdk/build-dyld.sh` (open header tree, `libcxx-cfg/__config_site`).
* `OUT`: a root that already holds `usr/lib/libSystem.B.dylib` (from `libsystem/tools/build.sh`); the three dylibs are written to it.

Counts of the last build: libunwind 6 objects, 42 exports; libc++abi 17 objects, 368 exports; libc++ 55 objects, about 2,000 exports.

## Differences from Apple's libc++
* `std::filesystem::copy_file` uses libc++'s own stream fallback, not `copyfile(3)`: Apple's `libcopyfile` needs ACL and membership calls that `libsystem_c` does not have yet (the build compiles a copy of `operations.cpp` with that one `#elif` switched off; the source stays as it is).
* Export list: compared with the libc++, libc++abi and libunwind of macOS 26.7 (names only): 0 names missing (2,396 of Apple's, ours has 23 more).  Typed `operator new/delete` in Apple's argument order, `std::__internal_log_hardening_failure` and `unw_resume_with_frames_walked` are in `compat/`.
* Not checked against Apple's: the ABI of every class, locale data (no locale files in the image yet).  `test/cxxtest.cpp` runs the same program against Apple's dylibs and ours.
* x86_64 only.

Source: LLVM (Apache 2.0 with LLVM exceptions).
