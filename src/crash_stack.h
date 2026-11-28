// CRASHBT: call stack of a Windows crash, for the timeline's CRASH notes. The new renderer (w13r) does not compile
// src/native/d3d/capture.cpp, so its crash reports had no stack. No allocation, no lock of ours. Host test (Wine):
// src/native/tests/crash-stack-test.cpp, run by tools/diag/build-crash-stack-test.sh.
#pragma once

#if defined(_WIN32)
#include <windows.h>

#include <cstddef>
#include <cstdint>

#include "timeline_core.h"

namespace wwe2k14::crash {

// Return addresses from the crash context, innermost first (frame 0 = the crash address).
inline size_t Walk(const CONTEXT& at, uintptr_t* out, size_t cap) {
  size_t n = 0;
#if defined(_M_X64) || defined(__x86_64__)
  CONTEXT c = at;
  ULONG_PTR lo = 0, hi = 0;
  GetCurrentThreadStackLimits(&lo, &hi);
  while (n < cap && (c.Rip || n == 0)) {  // a call through a null pointer starts at 0: its caller is on the stack
    out[n++] = uintptr_t(c.Rip);
    if (c.Rsp < lo || c.Rsp + 8 > hi || (c.Rsp & 7)) break;  // never read outside this thread's stack
    const uint64_t sp = c.Rsp;
    DWORD64 base = 0;
    if (PRUNTIME_FUNCTION f = RtlLookupFunctionEntry(c.Rip, &base, nullptr)) {
      void* data = nullptr;
      DWORD64 frame = 0;
      RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, c.Rip, f, &c, &data, &frame, nullptr);
    } else {  // leaf function, or a call through a bad pointer
      c.Rip = *reinterpret_cast<const DWORD64*>(c.Rsp);
      c.Rsp += 8;
    }
    if (c.Rsp <= sp) break;  // a stack that does not grow is broken
  }
#else
  (void)at; (void)out; (void)cap;
#endif
  return n;
}

// One note per call: "+0x3A33E2A +0x... " (RVAs inside the program; "?" for other modules). Returns frames consumed.
inline size_t FormatFrames(const uintptr_t* frames, size_t count, uintptr_t base, uintptr_t end, char* out, size_t cap) {
  size_t pos = 0, used = 0;
  out[0] = '\0';
  timeline::AppendText(out, cap, &pos, "stack");
  while (used < count && pos + 20 < cap) {
    const uintptr_t a = frames[used++];
    if (a >= base && a < end) {
      timeline::AppendText(out, cap, &pos, " +0x");
      timeline::AppendHex(out, cap, &pos, a - base);
    } else {
      timeline::AppendText(out, cap, &pos, " ?");
    }
  }
  return used;
}

}  // namespace wwe2k14::crash
#endif
