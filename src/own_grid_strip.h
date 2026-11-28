// GitHub #162/#192 (review 11-26): with imports in the main grid, the Custom / Downloaded / Managers lists open from the
// button strip (row 4) without a grid redraw, so an import page left on screen shows behind them. The mover hook already
// returns to page 0 when Down lands on the strip; the cursor placement sub_8285C8F8 can also put the cursor on the strip
// (an id not on the shown page). Same rule for both: cursor on row 4, no list open (player P+37068 == 0), page > 0.
#pragma once
#include <cstdint>

namespace owngridstrip {
constexpr uint32_t kStripRow = 4;
inline bool ResetToPage0(uint32_t cursor_row, uint32_t list_state, uint32_t page) {
  return cursor_row == kStripRow && list_state == 0 && page > 0;
}
}  // namespace owngridstrip
