// GitHub #160 (Fable 11-26): record +2 of the 204-byte wrestler record (chEtc DAT[6:8], the list index) is the sort key of
// the select/edit lists (sub_82927378, 56.cpp:5030: position = count of smaller keys, so two equal keys share a slot, the
// later overwrites the earlier and the next row stays empty = "Error Roster", OVERALL 0). The save holds the index the
// import had when the save was written; after a re-import with a different set the saved index can collide with another
// wrestler's (player's save: Bulldog 212 and Beth Phoenix 224 both 91). The live (just imported) index is unique, so for
// an imported id whose saved record is in use, the live index goes back over the saved one.
#pragma once
#include <cstdint>

namespace ownlist {
constexpr uint32_t kIndexAt = 2;  // big-endian u16 in the in-memory record
inline uint16_t Index(const uint8_t* rec) { return static_cast<uint16_t>((rec[kIndexAt] << 8) | rec[kIndexAt + 1]); }
inline bool InUse(const uint8_t* rec) { return rec[16] == 1 || rec[17] != 0; }
// live = the imported record before the save copy, saved = the record after it.
inline bool ShouldRestoreIndex(const uint8_t* live, const uint8_t* saved) {
  return InUse(live) && InUse(saved) && Index(live) != 0 && Index(live) != Index(saved);
}
}  // namespace ownlist

#include <map>
#include <set>
#include <vector>
namespace ownlist {
// Review 11-26: the live index can itself be taken in a save that still holds records of an earlier, larger import set.
// After the save copy: every own id whose (in-use) index is shared with another in-use record gets its live index when no
// other in-use record holds it, else the lowest index (1..999) no in-use record holds. Returns id -> new index.
struct Rec { uint32_t id; bool in_use; uint16_t index; };
inline std::map<uint32_t, uint16_t> PlanUnique(const std::vector<Rec>& recs, const std::map<uint32_t, uint16_t>& live_of_own) {
  std::map<uint16_t, int> count;
  for (const Rec& r : recs) if (r.in_use && r.index) ++count[r.index];
  std::map<uint32_t, uint16_t> out;
  // records not on their imported index move first; one already on its own index moves only if a clash is left
  std::vector<Rec> order;
  for (const Rec& r : recs) { const auto o = live_of_own.find(r.id); if (o != live_of_own.end() && o->second != r.index) order.push_back(r); }
  for (const Rec& r : recs) { const auto o = live_of_own.find(r.id); if (o != live_of_own.end() && o->second == r.index) order.push_back(r); }
  for (const Rec& r : order) {
    const auto own = live_of_own.find(r.id);
    if (own == live_of_own.end() || !r.in_use || !r.index || count[r.index] < 2) continue;
    uint16_t pick = 0;
    if (own->second && own->second != r.index && count[own->second] == 0) pick = own->second;
    for (uint16_t i = 1; !pick && i < 1000; ++i) if (count[i] == 0) pick = i;
    if (!pick) continue;
    --count[r.index];
    ++count[pick];
    out[r.id] = pick;
  }
  return out;
}
}  // namespace ownlist
