#include "../../arena_list.h"
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <vector>
static std::vector<uint8_t> Hex(const char* h) {
  std::vector<uint8_t> v;
  for (; h[0] && h[1]; h += 2) { unsigned b; std::sscanf(h, "%2x", &b); v.push_back(static_cast<uint8_t>(b)); }
  return v;
}
int main() {
  int bad = 0;
  arenalist::Line l;
  auto expect = [&](const char* text, bool ok, unsigned id, const char* tag, int ramp) {
    const bool got = arenalist::Parse(text, &l);
    if (got != ok || (ok && (l.id != id || std::strcmp(l.tag, tag) != 0 || l.ramp != ramp))) {
      std::printf("FAIL '%s'\n", text);
      ++bad;
    }
  };
  expect("10 W13_10 1\n", true, 10, "W13_10", 1);   // RAW IS WAR '97: raised stage, sloped ramp
  expect("18 W13_18 0\n", true, 18, "W13_18", 0);   // flat (Vengeance)
  expect("10 W13_10\n", true, 10, "W13_10", -1);    // list from an older launcher: template's value kept
  expect("10 W13_10 7\n", true, 10, "W13_10", -1);  // unknown type: not applied
  expect("120 W13_10 1\n", false, 0, "", 0);
  expect("junk\n", false, 0, "", 0);
  // Game records (misc01_Start.pac, 108 bytes): arena 5 = the flag template; 25 = WWE APPROVAL, a test stage whose film
  // byte +5 is 100 ("no /MOVT/M%03d film"): an import there got no entrance (owner laptop 11-27, BG25 match, no EVT files).
  const auto templ = Hex("479c0000050500052f4d4f562f4d303035000000000000000101010100000000000001000000000100000000ffffffffffff0000000000005a000000060000000000010300000c49419ca59c6d9d999e8da055a181a2e5a2ada369a6cda625a919abc9af2db091b070707000");
  const auto orig25 = Hex("5b9c000019640119000000000000000000000000000000000100000000000000000000000000000000000000ffffffffffff00000000000000000000000000000000000000000c49419ca59c6d9d999e8da055a181a2e5a2ada369a6cda625a919abc9af2db091b070707000");
  const auto orig10 = Hex("4c9c00000a15000a000000000000000000000000000000000100000000000001000000000000000000000000ffffffffffff00000000000000000000000000000000000000000c49419ca59c6d9d999e8da055a181a2e5a2ada369a6cda625a919abc9af2db091b070707000");
  auto check = [&](const std::vector<uint8_t>& orig, unsigned id) {
    std::vector<uint8_t> r = orig;
    arenalist::ImportRecordBytes(r.data(), templ.data(), id);
    if (r[arenalist::kFilmByte] != id) { std::printf("FAIL id %u: film byte %u, want %u\n", id, r[arenalist::kFilmByte], id); ++bad; }
    for (unsigned b = arenalist::kFlagFirst; b <= arenalist::kFlagLast; ++b) {
      if (r[b] != templ[b]) { std::printf("FAIL id %u: byte %u\n", id, b); ++bad; }
    }
    for (unsigned b = 0; b < arenalist::kRecSize; ++b)
      if ((b < arenalist::kFlagFirst || b > arenalist::kFlagLast) && b != arenalist::kFilmByte && r[b] != orig[b]) {
        std::printf("FAIL id %u: byte %u changed\n", id, b); ++bad;
      }
  };
  check(orig25, 25);  // RAW IS WAR '97 on 25 (owner's laptop): its own film M025
  check(orig10, 10);  // was 21 = another arena's film M021
  // The match apply step sub_822CB218 (3.cpp:68095-68113) turns entrances off for arena number 25 (stock test stage WWE APPROVAL)
  // after its own entrance test passed. Imported arenas on 25 must get the game's normal answer (owner laptop 11-27, run arena25-old).
  struct Case { unsigned arena; bool imported; uint32_t m468; uint8_t m50, m333; bool want; const char* what; };
  const Case cases[] = {
      {25, true, 1, 1, 1, true, "import on 25, entrances on -> entrances"},
      {25, false, 1, 1, 1, false, "stock test stage 25 keeps the game's rule"},
      {25, true, 1, 1, 0, false, "import on 25, entrances off stays off"},
      {25, true, 0, 1, 1, false, "game test fails (M+468 == 0)"},
      {25, true, 1, 0, 1, false, "game test fails (M+50 == 0)"},
      {10, true, 1, 1, 1, false, "other numbers: the game's own answer already stands"},
  };
  for (const Case& c : cases)
    if (arenalist::ImportOn25NeedsEntrances(c.arena, c.imported, c.m468, c.m50, c.m333) != c.want) {
      std::printf("FAIL %s\n", c.what); ++bad;
    }
  std::printf("%s\n", bad ? "arena-list FAIL" : "arena-list PASS");
  return bad != 0;
}
