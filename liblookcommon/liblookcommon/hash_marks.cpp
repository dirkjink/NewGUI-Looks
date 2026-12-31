// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/hash_marks.hpp>

#include <liblookcommon/drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

namespace lookcommon {

namespace gfx = ngui::gfx;
namespace layout = ngui::layout;
using ngui::HashMarkLocation;

namespace {

bool is_horizontal(const HashMarks& marks) {
  return marks.orientation == layout::Orientation::horizontal;
}

// The middle of the bar, across the slider.
float middle_of(const HashMarks& marks) {
  const gfx::Rect& bar = marks.bar;
  return is_horizontal(marks) ? (bar.y0 + bar.y1) / 2 : (bar.x0 + bar.x1) / 2;
}

bool stand_at(const HashMarks& marks, HashMarkLocation wanted) {
  return (static_cast<std::uint32_t>(marks.location) &
          static_cast<std::uint32_t>(wanted)) != 0;
}

}  // namespace

std::vector<gfx::Rect> hash_marks_at(const HashMarks& marks, float before,
                                     float after) {
  const gfx::Rect& bar = marks.bar;
  const bool horizontal = is_horizontal(marks);
  const float start = horizontal ? bar.x0 : bar.y0;
  const float length = (horizontal ? bar.width() : bar.height()) - marks.width;
  if (!has_area(bar) || !(length > 0) || !std::isfinite(length)) {
    return {};
  }
  // at least the two ends, at most as many as have room: the application's
  // count is unbounded
  constexpr float most = 4096;
  const auto fit = static_cast<std::int32_t>(
      std::min(std::floor(length / marks.closest) + 1, most));
  const std::int32_t count =
      std::clamp(marks.count, std::int32_t{2}, std::max(fit, std::int32_t{2}));
  const float step = length / static_cast<float>(count - 1);
  std::vector<gfx::Rect> places;
  const auto add_row = [&](float across) {
    for (std::int32_t i = 0; i < count; i++) {
      const float along = std::round(start + (static_cast<float>(i) * step));
      places.push_back(horizontal
                           ? gfx::Rect{along, across, along + marks.width,
                                       across + marks.length}
                           : gfx::Rect{across, along, across + marks.length,
                                       along + marks.width});
    }
  };
  if (stand_at(marks, HashMarkLocation::top_or_left)) {
    add_row(before);
  }
  if (stand_at(marks, HashMarkLocation::bottom_or_right)) {
    add_row(after);
  }
  return places;
}

std::vector<gfx::Rect> hash_marks_at_edges(const HashMarks& marks) {
  const gfx::Rect& bar = marks.bar;
  return is_horizontal(marks)
             ? hash_marks_at(marks, bar.y0, bar.y1 - marks.length)
             : hash_marks_at(marks, bar.x0, bar.x1 - marks.length);
}

std::vector<gfx::Rect> hash_marks_beside_groove(const HashMarks& marks,
                                                float thickness) {
  const float side = std::floor(middle_of(marks) - (thickness / 2));
  return hash_marks_at(marks, side - marks.length, side + thickness);
}

std::vector<gfx::Rect> hash_marks_beside_thumb(const HashMarks& marks,
                                               float size) {
  const float side = std::round(middle_of(marks) - (size / 2));
  return hash_marks_at(marks, side - marks.length, side + size);
}

void draw_hash_marks(gfx::Canvas& canvas, std::span<const gfx::Rect> marks,
                     const gfx::Color& color) {
  for (const gfx::Rect& mark : marks) {
    fill(canvas, mark, color);
  }
}

void draw_hash_marks(gfx::Canvas& canvas, std::span<const gfx::Rect> marks,
                     layout::Orientation orientation, const gfx::Color& first,
                     const gfx::Color& second) {
  for (const gfx::Rect& mark : marks) {
    gfx::Rect line = mark;
    gfx::Rect rest = mark;
    if (orientation == layout::Orientation::horizontal) {
      line.x1 = rest.x0 = mark.x0 + 1;
    } else {
      line.y1 = rest.y0 = mark.y0 + 1;
    }
    fill(canvas, line, first);
    fill(canvas, rest, second);
  }
}

}  // namespace lookcommon
