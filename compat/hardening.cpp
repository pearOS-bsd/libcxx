// SPDX-License-Identifier: BSD-2-Clause
// std::__internal_log_hardening_failure(const char*): the entry point that Apple's libc++ headers call when a hardening check fails in
// code built with the Apple-specific "observe" mode.  Behaviour as in Apple's libc++.1 (disassembled): report each caller (return address)
// once, at most 16 distinct callers, to stderr; later reports from a known caller are dropped.  Apple logs with os_log;
// we have no os_log yet.
#include <__config>
#include <cstdio>
#include <atomic>

_LIBCPP_BEGIN_NAMESPACE_STD

static std::atomic<int> state{0};
static unsigned reported_callers_count = 0;
static void* reported_callers[16];

_LIBCPP_EXPORTED_FROM_ABI void __internal_log_hardening_failure(const char* message) {
  void* caller = __builtin_return_address(0);
  int expected = 0;
  if (!state.compare_exchange_strong(expected, 1))
    return; // another thread is reporting
  bool known = reported_callers_count >= 16;
  for (unsigned i = 0; !known && i < reported_callers_count; ++i)
    known = reported_callers[i] == caller;
  if (!known) {
    reported_callers[reported_callers_count++] = caller;
    std::fputs(message, stderr);
  }
  state.store(0);
}

_LIBCPP_END_NAMESPACE_STD
