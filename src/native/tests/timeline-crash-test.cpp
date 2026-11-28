// CRASHBT end to end (Wine): the real timeline.cpp must leave the reason, the thread and the call stack in the file.
// argv[1] = av | thread | null | abort | throw | invalid | pure ; run by tools/diag/build-crash-stack-test.sh.
#if !defined(_WIN32)
#include <cstdio>
int main() { std::puts("Windows only: the gate runs it under Wine (tools/diag/build-crash-stack-test.sh)"); }
#else
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <string>

#include "../../timeline.h"

#include <windows.h>
#include <rex/diagnostics/observers.h>

namespace rex::diagnostics::observers {
void SetFileOpenObserver(FileOpenFn) noexcept {}
void SetFileReadObserver(FileReadFn) noexcept {}
void SetInputObserver(InputFn) noexcept {}
void SetCrashObserver(CrashFn) noexcept {}
}
namespace wwe2k14::hitch { std::string BuildId() { return "test"; } }

struct Base { Base() { Call(); } void Call() { F(); } virtual void F() = 0; };
struct Derived : Base { void F() override {} };

__declspec(noinline) void DoCrash(const char* how) {
  if (!std::strcmp(how, "av")) { *reinterpret_cast<volatile int*>(0x18) = 1; }
  if (!std::strcmp(how, "null")) { void (*volatile f)() = nullptr; f(); std::printf("back\n"); }
  if (!std::strcmp(how, "abort")) std::abort();
  if (!std::strcmp(how, "throw")) throw std::runtime_error("x");
  if (!std::strcmp(how, "invalid")) { char b[4]; strcpy_s(b, 4, "too long for it"); }
  if (!std::strcmp(how, "pure")) { Derived d; d.F(); }
  if (!std::strcmp(how, "thread")) { std::printf("crash on another thread\n"); CloseHandle(CreateThread(nullptr, 0, [](void*) -> DWORD { *reinterpret_cast<volatile int*>(0x18) = 1; return 0; }, nullptr, 0, nullptr)); Sleep(5000); }
}

int main(int argc, char** argv) {
  wwe2k14::timeline::Start("tl-out", "none.ini");
  DoCrash(argc > 1 ? argv[1] : "av");
  std::printf("did not crash\n");
  return 0;
}
#endif
