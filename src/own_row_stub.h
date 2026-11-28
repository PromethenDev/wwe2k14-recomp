// WWE 2K14's own leftover PRO row of an unused number, told apart by its entrance music. Measured on the 116 installed own numbers
// (stock chEtc CHAR/PRO): 115 hold 255; 372 is a copy of CM Punk's row (131: all 262 moves equal) and holds 131.
// 131 is also a real, selectable theme (CM Punk's), so for 372 the music alone is not enough: the leftover row is the one whose
// moves differ from the wrestler's own boot row (Fable review 11-26: a player who gives the 372 import theme 131 keeps his row;
// an import whose own theme is 131 is still told apart). A player who edits moves AND picks theme 131 in one session is the gap.
#pragma once
#include <cstdint>
namespace ownrow {
inline uint16_t StockStubMusic(uint32_t id) { return id == 372 ? 131 : 255; }
// now/boot: entrance music of the live row and of the boot copy; moves_differ: the live row's 262 move slots differ from the boot copy's
inline bool IsStockStub(uint32_t id, uint16_t now, uint16_t boot, bool moves_differ) {
  if (id == 372) return now == 131 && moves_differ;
  return now == StockStubMusic(id) && boot != now;
}
}  // namespace ownrow
