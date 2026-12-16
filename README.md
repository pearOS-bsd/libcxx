# libcxx

The C++ runtime of the system layer: `/usr/lib/system/libunwind.dylib`, `/usr/lib/libc++abi.dylib` and `/usr/lib/libc++.1.dylib` (with the link `libc++.dylib`), as Mach-O x86_64 dylibs, built on FreeBSD from LLVM's sources with `clang` and `ld64.lld`.  No file of Apple's is used.

**Status (2026-12-15):** builds and loads under `darwinator` with `kern.darwinator.use_cache=0` (libobjc, libdispatch and libxpc of pearOS load on top of it; see `docs/development/NO-MAC-M2.md` in pearOS-bsd/docs).  Layout as Apple's: `libc++.1` re-exports `libc++abi`, which re-exports `libunwind`.

    sh tools/build.sh LLVMDIR HDRS OUT

* `LLVMDIR`: a checkout of github.com/llvm/llvm-project (same release as the compiler, 21) with `libcxx`, `libcxxabi`, `libunwind` (include and src), `libc` (the shared headers that `charconv` includes) and `compiler-rt/lib/builtins` (for libsystem's `tools/compiler-rt.sh`).  Not stored here: the sources are fetched by the build, like dyld's.
* `HDRS`: the work directory of `pearOS-bsd/dyld` `tools/sdk/build-dyld.sh` (open header tree, `libcxx-cfg/__config_site`).
* `OUT`: a root that already holds `usr/lib/libSystem.B.dylib` (from `libsystem/tools/build.sh`); the three dylibs are written to it.

Counts of the last build: libunwind 6 objects, 42 exports; libc++abi 17 objects, 368 exports; libc++ 55 objects, about 2,000 exports.

## Differences from Apple's libc++
* `std::filesystem::copy_file` uses libc++'s own stream fallback, not `copyfile(3)`: Apple's `libcopyfile` needs ACL and membership calls that `libsystem_c` does not have yet (the build compiles a copy of `operations.cpp` with that one `#elif` switched off; the source stays as it is).
* Not checked against Apple's: the export list (Apple's libc++.1 has more names), the ABI of every class, locale data.  Only the loading and the use by libobjc, libdispatch and libxpc are tested so far.
* x86_64 only.

Source: LLVM (Apache 2.0 with LLVM exceptions).
