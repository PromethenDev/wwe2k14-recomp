#include "../../own_grid_strip.h"
#include <cstdio>
int main() {
  int bad = 0;
  if (!owngridstrip::ResetToPage0(4, 0, 1)) { std::puts("FAIL strip on import page"); ++bad; }
  if (owngridstrip::ResetToPage0(4, 0, 0)) { std::puts("FAIL page 0 already"); ++bad; }
  if (owngridstrip::ResetToPage0(3, 0, 1)) { std::puts("FAIL grid row"); ++bad; }
  if (owngridstrip::ResetToPage0(4, 3, 1)) { std::puts("FAIL list open (a redraw there crashed, run imp1126-x)"); ++bad; }
  std::puts(bad ? "own-grid-strip FAIL" : "own-grid-strip PASS");
  return bad != 0;
}
