// SPDX-License-Identifier: BSD-2-Clause
// unw_resume_with_frames_walked: exported by Apple's libunwind (macOS 26).  Disassembled: it makes the same virtual call as unw_resume
// (cursor->jumpto()) and returns UNW_EUNSPEC when that returns; the second argument (number of frames walked) is not used.
#include "libunwind.h"

extern "C" int __unw_resume(unw_cursor_t* cursor);

extern "C" __attribute__((visibility("default"))) int unw_resume_with_frames_walked(unw_cursor_t* cursor, unsigned) {
  return __unw_resume(cursor);
}
