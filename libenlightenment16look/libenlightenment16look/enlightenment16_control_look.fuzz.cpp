// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

// The drawing methods of the Enlightenment look with what a view hands them:
// any rectangle, state, border sides, orientation and label.
// lookcommon::testing::ControlLookFuzzer reads the input.

#include <libenlightenment16look/enlightenment16_look.hpp>

#include <liblookcommon/testing/control_look_fuzzer.hpp>
#include <libngui/gfx/color.hpp>

#include <cstddef>
#include <cstdint>

// libFuzzer's entry point; the name is fixed by libFuzzer.
// NOLINTNEXTLINE(readability-identifier-naming)
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* bytes,
                                      std::size_t byte_count) {
  // What is tested: The drawing methods of the Enlightenment look (frames,
  //   backgrounds, check boxes, radio buttons, scroll bars beside and over
  //   the content, sliders, tabs and their content, switches, steppers,
  //   menus with their rows, check marks and shadow, the rows of lists and
  //   the latches of outline lists and the layout of their rows, of every
  //   kind of list including the sidebars with their background, color
  //   wells in their three styles, the group's and menu bar's
  //   backgrounds, labels) and its metrics and sizes, in any order, light
  //   and dark, with arbitrary rectangles, states, border sides, colors,
  //   orientations, opacities and labels.
  // Success criteria: No call crashes or runs into undefined behavior
  //   (ASan, UBSan); every rectangle a frame or background method leaves is
  //   finite, as is an outline row's layout of a finite row, the menu's
  //   shadow insets and item margins are finite and not
  //   negative, and the canvas finishes into a display list.
  // Why it matters: Views hand the look their bounds and state as they are,
  //   also empty, inverted or huge ones, and labels in any bytes; the look
  //   draws in every window of an application, so one bad rectangle must
  //   not take the application down.
  static const lookcommon::testing::ControlLookFuzzer fuzzer(
      enlightenment16look::create_enlightenment16_look(),
      enlightenment16look::enlightenment16_palette(false),
      enlightenment16look::enlightenment16_palette(
          false, ngui::gfx::Color::from_rgba8(0xF3, 0x73, 0x29, 255)),
      {.spacing = 3, .lines = 2});
  fuzzer.run({bytes, byte_count});
  return 0;
}
