// SPDX-License-Identifier: BSD-2-Clause
// Typed operator new/delete overloads with the argument order of Apple's libc++abi (macOS 26): the type descriptor comes right after
// the pointer (delete) or the size (new), before the size / alignment / nothrow arguments.  The shims.cpp of LLVM (vendor/apple) has the
// type descriptor last, which no Apple client binds to; clients compiled with -ftyped-memory-operations (Apple's SDK) reference these.
// All of them forward to the untyped operators (the type descriptor only steers the allocator's bucket on Apple).
#include <cstddef>
#include <new>

namespace std { // purposefully not versioned, like align_val_t
enum class __type_descriptor_t : unsigned long long;
}

#define VIS __attribute__((visibility("default")))

VIS void* operator new(std::size_t sz, std::__type_descriptor_t, const std::nothrow_t& nt) noexcept { return ::operator new(sz, nt); }
VIS void* operator new(std::size_t sz, std::__type_descriptor_t, std::align_val_t al) { return ::operator new(sz, al); }
VIS void* operator new(std::size_t sz, std::__type_descriptor_t, std::align_val_t al, const std::nothrow_t& nt) noexcept {
  return ::operator new(sz, al, nt);
}

VIS void* operator new[](std::size_t sz, std::__type_descriptor_t, const std::nothrow_t& nt) noexcept { return ::operator new[](sz, nt); }
VIS void* operator new[](std::size_t sz, std::__type_descriptor_t, std::align_val_t al) { return ::operator new[](sz, al); }
VIS void* operator new[](std::size_t sz, std::__type_descriptor_t, std::align_val_t al, const std::nothrow_t& nt) noexcept {
  return ::operator new[](sz, al, nt);
}

VIS void operator delete(void* p, std::__type_descriptor_t, std::size_t sz) noexcept { ::operator delete(p, sz); }
VIS void operator delete(void* p, std::__type_descriptor_t, std::size_t sz, std::align_val_t al) noexcept { ::operator delete(p, sz, al); }
VIS void operator delete(void* p, std::__type_descriptor_t, const std::nothrow_t& nt) noexcept { ::operator delete(p, nt); }
VIS void operator delete(void* p, std::__type_descriptor_t, std::align_val_t al) noexcept { ::operator delete(p, al); }
VIS void operator delete(void* p, std::__type_descriptor_t, std::align_val_t al, const std::nothrow_t& nt) noexcept {
  ::operator delete(p, al, nt);
}

VIS void operator delete[](void* p, std::__type_descriptor_t, std::size_t sz) noexcept { ::operator delete[](p, sz); }
VIS void operator delete[](void* p, std::__type_descriptor_t, std::size_t sz, std::align_val_t al) noexcept { ::operator delete[](p, sz, al); }
VIS void operator delete[](void* p, std::__type_descriptor_t, const std::nothrow_t& nt) noexcept { ::operator delete[](p, nt); }
VIS void operator delete[](void* p, std::__type_descriptor_t, std::align_val_t al) noexcept { ::operator delete[](p, al); }
VIS void operator delete[](void* p, std::__type_descriptor_t, std::align_val_t al, const std::nothrow_t& nt) noexcept {
  ::operator delete[](p, al, nt);
}
