// CRASHBT host test (Wine): a crash four calls deep must name its callers; a broken stack must not loop or fault.
#if !defined(_WIN32)
#include <cstdio>
int main() { std::puts("Windows only: the gate runs it under Wine (tools/diag/build-crash-stack-test.sh)"); }
#else
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../../crash_stack.h"

extern "C" IMAGE_DOS_HEADER __ImageBase;
namespace cs = wwe2k14::crash;

__declspec(noinline) int Deep(volatile int* p) { return *p + 1; }
__declspec(noinline) int Middle(volatile int* p) { return Deep(p) * 3 + 1; }
__declspec(noinline) int Outer(volatile int* p) { return Middle(p) * 5 + 2; }

static bool In(uintptr_t a, const void* fn) {  // the frame belongs to fn (unwind tables name the function)
  DWORD64 base = 0;
  PRUNTIME_FUNCTION f = RtlLookupFunctionEntry(a, &base, nullptr);
  PRUNTIME_FUNCTION g = RtlLookupFunctionEntry(reinterpret_cast<DWORD64>(fn), &base, nullptr);
  return f && f == g;
}

static int g_bad = 0;
static void Check(bool ok, const char* what) {
  if (!ok) { std::printf("FAIL %s\n", what); ++g_bad; }
}

LONG WINAPI Filter(EXCEPTION_POINTERS* ep) {
  uintptr_t f[48];
  const size_t n = cs::Walk(*ep->ContextRecord, f, 48);
  Check(n >= 4 && n < 48, "walk ends");
  Check(f[0] == reinterpret_cast<uintptr_t>(ep->ExceptionRecord->ExceptionAddress), "frame 0 is the crash address");
  bool middle = false, outer = false;
  for (size_t i = 0; i < n; ++i) { middle |= In(f[i], (void*)&Middle); outer |= In(f[i], (void*)&Outer); }
  Check(middle && outer, "callers named");

  const auto base = reinterpret_cast<uintptr_t>(&__ImageBase);
  char text[104];
  size_t used = 0, notes = 0;
  while (used < n && notes < 40) { used += cs::FormatFrames(f + used, n - used, base, base + 0x1000000, text, sizeof text); ++notes; std::printf("%s\n", text); }
  Check(used == n, "all frames written");

  CONTEXT broken = *ep->ContextRecord;
  broken.Rsp = 0x10;
  broken.Rip = 0x18;
  Check(cs::Walk(broken, f, 48) == 1, "bad stack pointer: stops at once");
  std::printf(g_bad ? "crash-stack: %d failed\n" : "crash-stack: PASS\n", g_bad);
  std::fflush(stdout);
  TerminateProcess(GetCurrentProcess(), g_bad != 0);
  return 0;
}

int main(int argc, char**) {
  SetUnhandledExceptionFilter(&Filter);
  return Outer(argc > 5 ? &argc : reinterpret_cast<int*>(0x18));
}
#endif
