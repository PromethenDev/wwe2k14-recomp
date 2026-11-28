/**
 * @file    gpu/frame_abandon.h
 * @brief   WWE 2K14 #196: a frame that is not shown. Templates so the host test runs the code the game runs.
 * @license BSD 3-Clause License
 */
#pragma once

namespace bd::gpu {

// A minimized window has nothing to present into: the swap chain is left alone. Its own size cannot tell, because the
// DXGI and D3D11 chains keep the old size while the window is 0x0 (a borderless window may keep a small size: iconic).
constexpr bool WindowShowsNothing(bool iconic, long width, long height) {
  return iconic || width <= 0 || height <= 0;
}

// The frame slot always moves on, also when the list was already closed by a swap chain rebuild or a readback:
// only the move rewinds the slot's upload memory and frees what it dropped.
template <class SubmitOpenList, class Advance>
void EndUnshownFrame(bool list_open, SubmitOpenList &&submit, Advance &&advance) {
  if (list_open)
    submit();
  advance();
}

}  // namespace bd::gpu
