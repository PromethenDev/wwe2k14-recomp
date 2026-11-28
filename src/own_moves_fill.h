// #195: an imported wrestler's EMPTY move slots in an older save are filled from the import (an empty slot softlocks both wrestlers).
// The save holds every wrestler's 1272-byte row and its load copies them over the imported rows, so the importer's own fix does not reach it.
// Only slots the game normally fills (>= 90 % of playable rows) are filled; a slot that holds any move is never changed.
#pragma once
#include <array>
#include <cstdint>
#include <set>
#include <vector>

namespace ownslots {
constexpr uint32_t kRowSize = 1272, kFirstMove = 3, kEndMove = 262;  // u16 index in the live row = importer slot - 2
constexpr uint32_t kMinRows = 50;                                    // fewer playable rows than this: not loaded, change nothing

struct FillCount {
  uint32_t rows = 0;
  std::array<uint32_t, kEndMove> filled{};
};
inline uint16_t Move(const uint8_t* row, uint32_t i) { return uint16_t((uint32_t(row[2 * i]) << 8) | row[2 * i + 1]); }
inline uint32_t FilledSlots(const uint8_t* row) {
  uint32_t n = 0;
  for (uint32_t i = kFirstMove; i < kEndMove; ++i) n += Move(row, i) != 0;
  return n;
}
// One wrestler's row (guest order) into the count. Skips empty rows and templates (u16 at +572 == 255, as the importer does).
inline void CountRow(const uint8_t* row, FillCount* c) {
  if (Move(row, 286) == 255 || FilledSlots(row) < 50) return;
  ++c->rows;
  for (uint32_t i = kFirstMove; i < kEndMove; ++i) c->filled[i] += Move(row, i) != 0;
}
// Fills `saved`'s empty common slots from `imported`; returns how many. An empty row on either side is left alone.
// `barred`: the game's 98 owner-bound moves (0x82047148); its load check sub_8290DDD8 rolls a whole row back over one of them.
// A stub saved row (+572 == 255) is the row keeper's business.
inline int FillEmptyMoves(uint8_t* saved, const uint8_t* imported, const FillCount& c, const std::set<uint16_t>& barred) {
  if (c.rows < kMinRows || Move(saved, 286) == 255 || FilledSlots(saved) < 50 || FilledSlots(imported) < 50) return 0;
  int n = 0;
  for (uint32_t i = kFirstMove; i < kEndMove; ++i) {
    if (Move(saved, i) || !Move(imported, i) || barred.count(Move(imported, i)) || c.filled[i] * 10 < c.rows * 9) continue;
    saved[2 * i] = imported[2 * i];
    saved[2 * i + 1] = imported[2 * i + 1];
    ++n;
  }
  return n;
}
}  // namespace ownslots
