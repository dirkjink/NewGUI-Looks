// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief ControlLookFuzzer: a fuzz target's input as calls of the drawing
/// methods of a look.

#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/test/look_calls.hpp>

#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace lookcommon::testing {

/// How many hash marks a look may draw along a slider, whatever number the
/// application asks for: 2 * lines * (length / spacing + 2) operations.
struct HashMarkLimit {
  float spacing = 2;  ///< The least distance of two marks, in pixels.
  float lines = 1;    ///< How many lines a mark has on each side of the bar.
};

/// Calls the drawing methods of a look with what a view hands them - any
/// rectangle, state, border sides, orientation and label - and checks what
/// they leave.
///
/// The input is read as a sequence of calls: a byte chooses the method, its
/// high bit the palette, and the bytes after it are the arguments, until the
/// input is used up. A broken invariant ends the program with std::abort().
class ControlLookFuzzer {
 public:
  /// \param look The look; not null.
  /// \param palette The palette of the calls without the high bit.
  /// \param other_palette The palette of those with it: the dark one, or one
  /// with another accent.
  /// \param hash_marks How many hash marks the look may draw.
  ControlLookFuzzer(std::shared_ptr<const ngui::look::ControlLook> look,
                    const ngui::look::Palette& palette,
                    const ngui::look::Palette& other_palette,
                    const HashMarkLimit& hash_marks = {});

  /// Makes the calls of one input.
  /// \param data The input, any bytes.
  void run(std::span<const std::uint8_t> data) const;

 private:
  std::shared_ptr<const ngui::look::ControlLook> look_;
  ngui::look::Palette palette_;
  ngui::look::Palette other_palette_;
  HashMarkLimit hash_marks_;
  std::vector<ngui::test::LookCall> calls_;  // they refer to *look_
};

}  // namespace lookcommon::testing
