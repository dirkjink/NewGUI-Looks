// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief Where the marks along a slider stand, and how they are drawn.

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>

#include <cstdint>
#include <span>
#include <vector>

namespace lookcommon {

/// The marks along a slider, as ControlLook::draw_slider_hash_marks() is asked
/// for them, and their measures in the look.
struct HashMarks {
  /// The slider's bar with the marks' length on either side.
  ngui::gfx::Rect bar{};
  /// How many the application wants; there are at least the two at the ends.
  std::int32_t count = 0;
  /// The sides they stand on.
  ngui::HashMarkLocation location = ngui::HashMarkLocation::none;
  /// The slider's direction.
  ngui::layout::Orientation orientation = ngui::layout::Orientation::horizontal;
  float length = 0;   ///< How long a mark is, across the slider.
  float width = 1;    ///< How wide a mark is, along the slider.
  float closest = 2;  ///< The least distance from one mark to the next.
};

/// The marks of a slider, spread evenly from one end of the bar to the other,
/// on whole pixels along it.
/// \param marks The marks.
/// \param before Where those above or left of the slider start, across it.
/// \param after Where those below or right of it start.
/// \return The marks, those above or left first; none in an empty bar or in one
/// that is no wider than a mark.
[[nodiscard]] std::vector<ngui::gfx::Rect> hash_marks_at(const HashMarks& marks,
                                                         float before,
                                                         float after);

/// The marks of a slider at the outer edges of its bar.
/// \param marks The marks.
/// \return The marks as from hash_marks_at().
[[nodiscard]] std::vector<ngui::gfx::Rect> hash_marks_at_edges(
    const HashMarks& marks);

/// The marks of a slider beside its groove in the middle of the bar, which
/// starts on the whole pixel above or left of its place.
/// \param marks The marks.
/// \param thickness How thick the groove is.
/// \return The marks as from hash_marks_at().
[[nodiscard]] std::vector<ngui::gfx::Rect> hash_marks_beside_groove(
    const HashMarks& marks, float thickness);

/// The marks of a slider beside its thumb or frame in the middle of the bar,
/// which starts on the whole pixel nearest to its place.
/// \param marks The marks.
/// \param size How large the thumb or the frame is, across the slider.
/// \return The marks as from hash_marks_at().
[[nodiscard]] std::vector<ngui::gfx::Rect> hash_marks_beside_thumb(
    const HashMarks& marks, float size);

/// Draws marks in one color.
/// \param canvas The canvas.
/// \param marks The marks, from one of the functions above.
/// \param color Their color.
void draw_hash_marks(ngui::gfx::Canvas& canvas,
                     std::span<const ngui::gfx::Rect> marks,
                     const ngui::gfx::Color& color);

/// Draws marks of two lines side by side, which look raised or carved.
/// \param canvas The canvas.
/// \param marks The marks, from one of the functions above, two lines wide.
/// \param orientation The slider's direction.
/// \param first The color of the upper or left line, 1 wide.
/// \param second The color of the rest.
void draw_hash_marks(ngui::gfx::Canvas& canvas,
                     std::span<const ngui::gfx::Rect> marks,
                     ngui::layout::Orientation orientation,
                     const ngui::gfx::Color& first,
                     const ngui::gfx::Color& second);

}  // namespace lookcommon
