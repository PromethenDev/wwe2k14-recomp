// Imported-arena list line (WWE2K14_ARENA_LIST, written by the launcher): "id tag [ramp]".
// ramp = the source arena's record byte +31 (0 flat aisle, 1 raised stage + sloped ramp; WWE '13 misc.pac records).
// GitHub #192/#144 (Fable 11-26): the game reads the ramp type from record +31 (sub_822C4930, 3.cpp:51780) and the walk
// height from it (sub_82613C60, 31.cpp:12708: 0 = floor height; non-zero = raised stage + ramp, 2 swaps three constants). arena_page.cpp
// copied record bytes 24-43 from the flat template arena 5, so raised imported arenas (RAW IS WAR '97 ...) were walked at
// floor height, through the ramp. Older lists without the column keep the template's value (-1 = not given).
#pragma once
#include <cstdint>
#include <cstdio>

namespace arenalist {
constexpr uint32_t kRampTypeByte = 31;
constexpr uint32_t kRecSize = 108;
constexpr uint32_t kFlagFirst = 24, kFlagLast = 43;  // match-type permission bytes, taken from the template arena
// Record +5 = stage film number: sub_8225CB38 (0.cpp:30767) formats it as '/MOVT/M%03d' (0x82000F44); 100 or more = no
// film, the loader returns 0. Stock: own number for real arenas, 21 for free slots, 100 for test stages 24-26.
constexpr uint32_t kFilmByte = 5;
struct Line { unsigned id = 0; char tag[64] = {0}; int ramp = -1; };
inline bool Parse(const char* text, Line* out) {
  Line l;
  int ramp = -1;
  const int n = std::sscanf(text, "%u %63s %d", &l.id, l.tag, &ramp);
  if (n < 2 || l.id >= 100) return false;
  l.ramp = (n == 3 && ramp >= 0 && ramp <= 2) ? ramp : -1;
  *out = l;
  return true;
}
// Per-import edits of one 108-byte arena record (single bytes, so guest byte order does not matter). The ramp type
// (+31, inside the flag block) is written afterwards by arena_page.cpp from the list.
inline void ImportRecordBytes(uint8_t* rec, const uint8_t* templ, unsigned id) {
  for (uint32_t b = kFlagFirst; b <= kFlagLast; ++b) rec[b] = templ[b];
  rec[kFilmByte] = static_cast<uint8_t>(id);  // the launcher installs the import's film as MOVT/M<id>
}
// Match apply sub_822CB218 (3.cpp:68095-68113): G+447 = 1 means no entrances (the entrance list builder sub_823242D8 exits,
// 6.cpp:52807-52809). With entrances on (M+468 != 0, M+50 != 0, M+333 == 1) it writes 0, then puts 1 back when the arena
// number M+532 is 25 (stock test stage WWE APPROVAL). True = the arena is an import on 25 and the game's own test passed:
// the hook writes 0 again.
constexpr unsigned kNoEntranceArena = 25;
constexpr uint32_t kMArena = 532, kMEntr468 = 468, kMEntr50 = 50, kMEntr333 = 333, kGNoEntrances = 447;
inline bool ImportOn25NeedsEntrances(unsigned arena, bool imported, uint32_t m468, uint8_t m50, uint8_t m333) {
  return arena == kNoEntranceArena && imported && m468 != 0 && m50 != 0 && m333 == 1;
}
}  // namespace arenalist
