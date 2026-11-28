#include "../../own_list_index.h"
#include <cstdio>
#include <cstring>
int main() {
  int bad = 0;
  auto rec = [](uint16_t index, uint8_t on, uint8_t addon) {
    static uint8_t r[8][204]; static int n = 0; uint8_t* p = r[n++ % 8];
    std::memset(p, 0, 204); p[2] = uint8_t(index >> 8); p[3] = uint8_t(index); p[16] = on; p[17] = addon; return p;
  };
  // player's save (#160): Bulldog's saved index 91 collides; the import gave him 117 -> restore
  if (!ownlist::ShouldRestoreIndex(rec(117, 1, 2), rec(91, 1, 2))) { std::puts("FAIL restore"); ++bad; }
  if (ownlist::ShouldRestoreIndex(rec(91, 1, 2), rec(91, 1, 2))) { std::puts("FAIL same index"); ++bad; }
  if (ownlist::ShouldRestoreIndex(rec(117, 1, 2), rec(0, 0, 0))) { std::puts("FAIL empty saved record (other keeper)"); ++bad; }
  if (ownlist::ShouldRestoreIndex(rec(0, 0, 0), rec(91, 1, 2))) { std::puts("FAIL no live record"); ++bad; }
  // review case: the live index 117 is held by a record left from an earlier import (id 400) -> lowest free index instead
  {
    std::vector<ownlist::Rec> recs{{212, true, 91}, {224, true, 91}, {400, true, 117}, {164, true, 90}, {300, false, 5}};
    const auto plan = ownlist::PlanUnique(recs, {{212, 91}, {224, 117}});
    if (!(plan.size() == 1 && plan.count(224) && plan.at(224) == 1)) { std::puts("FAIL unique plan (taken live index)"); ++bad; }
    std::vector<ownlist::Rec> recs2{{212, true, 91}, {224, true, 91}, {164, true, 90}};
    const auto plan2 = ownlist::PlanUnique(recs2, {{212, 91}, {224, 117}});
    if (!(plan2.size() == 1 && plan2.at(224) == 117)) { std::puts("FAIL unique plan (free live index)"); ++bad; }
    if (!ownlist::PlanUnique({{212, true, 91}, {224, true, 92}}, {{212, 91}, {224, 92}}).empty()) { std::puts("FAIL no clash"); ++bad; }
  }
  std::puts(bad ? "own-list-index FAIL" : "own-list-index PASS");
  return bad != 0;
}
