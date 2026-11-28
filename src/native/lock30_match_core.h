// G41 (#41, #46): Locked 30 waits for the game's first 60->30 switch, which comes at the first entrance. With entrances
// off it never comes, and the match runs at 60 (slow motion on a PC that cannot hold 60). Host test:
// src/native/tests/lock30_match_test.cpp.
#pragma once

#include <cstdint>

namespace wwe2k14::lock30 {

constexpr uint32_t kMatchLayout = 0x83625D68;  // table sub_82800828 hands to sub_827DDC78 when a match loads (run g41-trace)
constexpr uint32_t kMatchLayoutExtra = 0x83625D70;  // follows it at once for match types 20-23 (sub_824F75F8, 21.cpp:60459)
constexpr uint64_t kWaitUs = 8'000'000;        // the game's own switch came 6.3 s after the layout with entrances on

class MatchLock {
 public:
  // Every memory-layout change: a match layout starts the wait, any other (menus) ends it.
  void OnLayout(uint32_t table, uint64_t now_us) {
    if (table == kMatchLayoutExtra) return;
    since_us_ = table == kMatchLayout ? (now_us ? now_us : 1) : 0;
  }
  // Frame end, only while the lock is wanted and not active yet. True = call the game's own 60->30 switch now.
  bool ShouldEngage(uint32_t rate, uint64_t now_us) const {
    return since_us_ != 0 && rate == 60 && now_us - since_us_ >= kWaitUs;
  }

 private:
  uint64_t since_us_ = 0;
};

}  // namespace wwe2k14::lock30
