// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

// The window frame of the Windows Classic look with the state a window hands
// it: any window look, flags, content size, focus, title, pressed button and
// part under the mouse. lookcommon::testing::fuzz_window_decorator() reads the
// input.

#include <libwindowsclassiclook/windows_classic_look.hpp>

#include <liblookcommon/testing/window_decorator_fuzzer.hpp>

#include <cstddef>
#include <cstdint>

// libFuzzer's entry point; the name is fixed by libFuzzer.
// NOLINTNEXTLINE(readability-identifier-naming)
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* bytes,
                                      std::size_t byte_count) {
  // What is tested: The Windows Classic look's window frame with an arbitrary
  //   window look, flags, content size (also negative or huge), focus,
  //   title bytes, pressed button and part under the mouse: its geometry,
  //   its drawing, and the parts at arbitrary points.
  // Success criteria: Nothing crashes or runs into undefined behavior
  //   (ASan, UBSan); the bounds hold the content; every button, the title
  //   bar, the shape the content is cut to and the areas that resize lie in the
  //   bounds; a point in the middle of
  //   a non-empty content is no part of the frame; a point the frame calls a
  //   button lies in that button.
  // Why it matters: The window hands the frame its size and title as they
  //   are - a window can be resized to nothing, a title comes from a file
  //   name or a document; a frame that drew outside its bounds or claimed
  //   the content would take the views' clicks.
  static const auto look = windowsclassiclook::create_windows_classic_look();
  lookcommon::testing::fuzz_window_decorator(*look, {bytes, byte_count});
  return 0;
}
