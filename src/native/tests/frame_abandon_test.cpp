// WWE 2K14 #196: minimized in windowed mode -> upload memory of the frame slot never recycled -> frozen.
#include <cstdio>

#include "../w13r/src/reblue/gpu/frame_abandon.h"

int main() {
  using namespace bd::gpu;
  int bad = 0;
  auto check = [&](bool ok, const char *what) {
    if (!ok) { std::printf("FAIL %s\n", what); ++bad; }
  };
  check(WindowShowsNothing(false, 0, 0), "0x0 client area");
  check(WindowShowsNothing(true, 160, 28), "borderless minimized window keeps a small size");
  check(!WindowShowsNothing(false, 1280, 720), "normal window");

  // 600 unshown frames, each using upload memory; a rebuild closes the list first in half of them.
  for (int mode = 0; mode < 3; ++mode) {
    int used = 0, peak = 0, submits = 0, open_frames = 0;
    for (int f = 0; f < 600; ++f) {
      peak = peak > ++used ? peak : used;
      const bool open = mode == 0 || (mode == 1 && f % 2);
      open_frames += open;
      EndUnshownFrame(open, [&] { ++submits; }, [&] { used = 0; });
    }
    check(peak == 1, "upload memory grows while frames are not shown");
    check(submits == open_frames, "only an open list is submitted");
  }
  std::printf(bad ? "frame_abandon: %d failed\n" : "frame_abandon: PASS\n", bad);
  return bad != 0;
}
