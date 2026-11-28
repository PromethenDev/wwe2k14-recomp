#include "../../own_row_stub.h"
#include <cstdio>
int main() {
  struct { uint32_t id; uint16_t now, boot; bool moves_differ, want; } t[] = {
      {476, 255, 30, true, true},   {476, 30, 30, false, false}, {476, 255, 255, true, false},
      {372, 131, 348, true, true},  // the leftover (CM Punk copy) over Kane '16
      {372, 131, 348, false, false},  // the player gave the 372 import theme 131: his own row stays (review scenario A)
      {372, 131, 131, true, true},  // the import's own theme is 131 (donor music): the leftover is still found (scenario B)
      {372, 348, 348, false, false}, {213, 131, 30, true, false},
  };
  int bad = 0;
  for (auto& c : t)
    if (ownrow::IsStockStub(c.id, c.now, c.boot, c.moves_differ) != c.want) { std::printf("FAIL id %u now %u boot %u\n", c.id, c.now, c.boot); ++bad; }
  std::printf("%s\n", bad ? "own-row-stub FAIL" : "own-row-stub PASS");
  return bad != 0;
}
