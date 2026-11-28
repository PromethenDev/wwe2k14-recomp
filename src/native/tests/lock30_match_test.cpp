// G41: Locked 30 with entrances off.
#include <cstdio>

#include "../lock30_match_core.h"

int main() {
  using namespace wwe2k14::lock30;
  int bad = 0;
  auto check = [&](bool ok, const char* what) {
    if (!ok) { std::printf("FAIL %s\n", what); ++bad; }
  };
  constexpr uint64_t s = 1'000'000;
  MatchLock m;
  check(!m.ShouldEngage(60, 500 * s), "boot: never");
  m.OnLayout(0x83625BF8, 1 * s);  // boot
  m.OnLayout(0x83626018, 2 * s);  // menus
  check(!m.ShouldEngage(60, 500 * s), "menus: never (S3-33c)");
  m.OnLayout(kMatchLayout, 600 * s);
  check(!m.ShouldEngage(60, 607 * s), "the game's own switch goes first");
  check(m.ShouldEngage(60, 608 * s), "entrances off: engages");
  check(!m.ShouldEngage(30, 700 * s), "already 30");
  check(!m.ShouldEngage(50, 700 * s), "PAL rate untouched");
  m.OnLayout(0x83626018, 900 * s);
  check(!m.ShouldEngage(60, 2000 * s), "back in the menus");
  m.OnLayout(0x83625D70, 950 * s);
  check(!m.ShouldEngage(60, 2000 * s), "the extra table alone is not a match");
  m.OnLayout(kMatchLayout, 1000 * s);
  m.OnLayout(0x83625D70, 1000 * s);
  check(m.ShouldEngage(60, 1008 * s), "match types 20-23 use a second table");
  m.OnLayout(kMatchLayout, 0);
  check(m.ShouldEngage(60, 9 * s), "layout at time 0");
  std::printf(bad ? "lock30_match: %d failed\n" : "lock30_match: PASS\n", bad);
  return bad != 0;
}
