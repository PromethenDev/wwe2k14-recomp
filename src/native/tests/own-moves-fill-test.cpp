// Host test: empty move slots of imported wrestlers in an older save (own_moves_fill.h, #195).
#include "../../own_moves_fill.h"
#include <cstdio>
using namespace ownslots;
static int bad = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); ++bad; } } while (0)
static void Set(std::vector<uint8_t>& r, uint32_t i, uint16_t v) { r[2 * i] = uint8_t(v >> 8); r[2 * i + 1] = uint8_t(v); }
static std::vector<uint8_t> Row(uint16_t base) {
  std::vector<uint8_t> r(kRowSize, 0);
  for (uint32_t i = 0; i < 284; ++i) Set(r, i, uint16_t(base + i));
  return r;
}
int main() {
  FillCount c;
  for (int k = 0; k < 90; ++k) {
    auto r = Row(uint16_t(1000 + k));
    if (k >= 70) Set(r, 147, 0);  // filled by 78 %: empty is normal there
    CountRow(r.data(), &c);
  }
  auto templ = Row(9000); Set(templ, 286, 255); CountRow(templ.data(), &c);
  std::vector<uint8_t> zero(kRowSize, 0); CountRow(zero.data(), &c);
  CHECK(c.rows == 90 && c.filled[16] == 90 && c.filled[147] == 70);
  const auto import = Row(50000);
  auto saved = Row(20000);       // the player's own moves everywhere...
  Set(saved, 16, 0);             // ...but Kane's hole (importer slot 18)
  Set(saved, 147, 0); Set(saved, 2, 0); Set(saved, 262, 0); Set(saved, 283, 0);
  const auto before = saved;
  CHECK(FillEmptyMoves(saved.data(), import.data(), c, {}) == 1);
  CHECK(Move(saved.data(), 16) == 50016);
  for (uint32_t i = 0; i < kRowSize; ++i) if (i / 2 != 16) CHECK(saved[i] == before[i]);  // nothing else moves
  CHECK(FillEmptyMoves(saved.data(), import.data(), c, {}) == 0);
  auto gap = before; auto no = import; Set(no, 16, 0);
  CHECK(FillEmptyMoves(gap.data(), no.data(), c, {}) == 0);      // the import has none either
  CHECK(FillEmptyMoves(zero.data(), import.data(), c, {}) == 0); // empty saved row: the row keeper's business
  gap = before;
  std::vector<uint8_t> none(kRowSize, 0);
  CHECK(FillEmptyMoves(gap.data(), none.data(), c, {}) == 0 && gap == before);
  FillCount few; CountRow(import.data(), &few);
  CHECK(FillEmptyMoves(gap.data(), import.data(), few, {}) == 0 && gap == before);
  gap = before;
  CHECK(FillEmptyMoves(gap.data(), import.data(), c, {50016}) == 0 && gap == before);  // an owner-bound move is never put in
  Set(gap, 286, 255);
  CHECK(FillEmptyMoves(gap.data(), import.data(), c, {}) == 0);                          // stub row
  if (!bad) std::puts("own-moves-fill: PASS");
  return bad != 0;
}
