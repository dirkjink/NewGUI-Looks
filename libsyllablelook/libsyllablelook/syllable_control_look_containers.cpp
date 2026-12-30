// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsyllablelook/private/syllable_colors.hpp>
#include <libsyllablelook/private/syllable_control_look.hpp>
#include <libsyllablelook/private/syllable_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cstdint>
#include <optional>

// The look Syllable's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/syllable-look.md.

namespace syllablelook::details {

using ngui::look::ControlState;

namespace {

// --- Groups: the line, and room for the content ---
constexpr float group_inset = 3;

// --- Tabs: how much lower those are whose page is not shown, how much is cut
// off their first corner, and where the line of the focus lies ---
constexpr float tab_step = 2;
constexpr int tab_cut = 3;
constexpr float tab_focus_inset = 4;

// --- Progress bars and scroll bars, with their lines ---
constexpr float bar_height = 18;
constexpr float scroll_bar_size = 16;

// The side of a tab at which its page lies.
Border page_side(Border side) {
  switch (side) {
    case Border::top:
      return Border::bottom;
    case Border::bottom:
      return Border::top;
    case Border::left:
      return Border::right;
    case Border::right:
      return Border::left;
  }
  return Border::bottom;
}

// Turns a tab above its page into one at another side.
class TabPlace {
 public:
  TabPlace(const gfx::Rect& rect, Border side) : rect_(rect), side_(side) {}

  // How long the tab is along its bar, and how high above the page.
  [[nodiscard]] float length() const {
    return is_level() ? rect_.width() : rect_.height();
  }
  [[nodiscard]] float height() const {
    return is_level() ? rect_.height() : rect_.width();
  }

  // A part of the tab, counted from its start and from what is farthest from
  // the page.
  [[nodiscard]] gfx::Rect part(const gfx::Rect& of) const {
    switch (side_) {
      case Border::top:
        break;
      case Border::bottom:
        return {rect_.x0 + of.x0, rect_.y1 - of.y1, rect_.x0 + of.x1,
                rect_.y1 - of.y0};
      case Border::left:
        return {rect_.x0 + of.y0, rect_.y0 + of.x0, rect_.x0 + of.y1,
                rect_.y0 + of.x1};
      case Border::right:
        return {rect_.x1 - of.y1, rect_.y0 + of.x0, rect_.x1 - of.y0,
                rect_.y0 + of.x1};
    }
    return {rect_.x0 + of.x0, rect_.y0 + of.y0, rect_.x0 + of.x1,
            rect_.y0 + of.y1};
  }

  // Whether what is farthest from the page has the light of the look.
  [[nodiscard]] bool is_lit() const {
    return side_ == Border::top || side_ == Border::left;
  }

 private:
  [[nodiscard]] bool is_level() const {
    return side_ == Border::top || side_ == Border::bottom;
  }

  gfx::Rect rect_{};
  Border side_ = Border::top;
};

// The two lines around a tab and its surface, without the corner that is cut
// off. Where the \a chosen one meets its page, the lines of that go on.
void draw_tab_shape(gfx::Canvas& canvas, const TabPlace& place,
                    const Face& face, bool chosen) {
  const float length = place.length();
  const float height = place.height();
  constexpr auto corner = static_cast<float>(tab_cut);
  if (length < 2 * corner || height < corner + line_width) {
    return;
  }
  const auto draw = [&](const gfx::Rect& part, const gfx::Color& color) {
    fill(canvas, place.part(part), color);
  };
  const gfx::Color outer = place.is_lit() ? face.outer_first : face.outer_last;
  const gfx::Color inner = place.is_lit() ? face.inner_first : face.inner_last;
  // the surface, row by row where the corner is
  for (int row = 1; row <= tab_cut; row++) {
    const auto down = static_cast<float>(row);
    draw({corner - down, down, length, down + 1}, face.inside);
  }
  draw({line_width, corner + 1, length, height}, face.inside);
  draw({corner, 0, length, line_width}, outer);
  draw({corner + 1, line_width, length - line_width, 2 * line_width}, inner);
  // the last side, with the shadow
  const float end = height - (chosen ? 2 * line_width : 0);
  draw({length - (2 * line_width), 2 * line_width, length - line_width, end},
       face.inner_last);
  draw({length - line_width, 2 * line_width, length, end}, face.outer_last);
  // the first one, down the cut and then straight
  for (int row = 1; row <= tab_cut; row++) {
    const auto down = static_cast<float>(row);
    const float left = corner - down;
    draw({left, down, left + line_width, down + 1}, face.outer_first);
    draw({left + (2 * line_width), down, left + (3 * line_width), down + 1},
         face.inner_first);
  }
  draw({0, corner + 1, line_width, height}, face.outer_first);
  draw({line_width, corner + 1, 2 * line_width, height}, face.inner_first);
  if (chosen) {
    const float middle = end + line_width;
    draw({length - (2 * line_width), end, length, middle}, outer);
    draw({length - (2 * line_width), middle, length, height}, inner);
    draw({0, middle, line_width, height}, inner);
  }
}

// A tab: it lies over the last pixel of the one before it. The chosen one
// covers the lines of the page.
void draw_tab(DrawContext& context, const gfx::Rect& rect, bool chosen,
              ControlStateFlags flags, Border side) {
  if (!has_area(rect)) {
    return;
  }
  const Border page = page_side(side);
  const Theme theme = theme_of(context.palette);
  const gfx::Rect tab = chosen ? rect
                               : inset_sides(inset_sides(rect, tab_step, side),
                                             2 * line_width, page);
  if (!has_area(tab)) {
    return;
  }
  draw_tab_shape(context.canvas, TabPlace(tab, side), page_face(theme), chosen);
  if (shows_focus(flags)) {
    gfx::Rect line = rect.inset_by_copy(tab_focus_inset, tab_focus_inset);
    draw_focus(context.canvas, line);
  }
}

// The thumb of a scroll bar.
void draw_thumb(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                layout::Orientation orientation) {
  draw_face(canvas, rect, raised_face(theme, theme.paper));
  draw_grips(canvas, rect, theme, orientation == layout::Orientation::vertical);
}

}  // namespace

// --- Progress bars ---

void SyllableControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          const gfx::Color& bar_color,
                                          float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, bar_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  // one line, and the color right beside it
  const Theme theme = theme_of(context.palette);
  gfx::Rect inside = bar;
  draw_lines(context.canvas, inside, black);
  fill(context.canvas, inside, theme.paper);
  fill(
      context.canvas,
      {inside.x0, inside.y0, std::min(progress_position, inside.x1), inside.y1},
      bar_color);
}

// --- Tabs ---

void SyllableControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags /*flags*/,
                                         BorderFlags /*borders*/,
                                         BorderStyle /*border_style*/,
                                         Border side) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  fill(context.canvas, rect, theme.paper);
  // the lines of the page lie in the bar
  const Border page = page_side(side);
  gfx::Rect edge = rect;
  switch (page) {
    case Border::bottom:
      edge.y0 = edge.y1 - (2 * line_width);
      break;
    case Border::top:
      edge.y1 = edge.y0 + (2 * line_width);
      break;
    case Border::right:
      edge.x0 = edge.x1 - (2 * line_width);
      break;
    case Border::left:
      edge.x1 = edge.x0 + (2 * line_width);
      break;
  }
  // that side of the page which is towards the tabs
  draw_edges(context.canvas, edge, page_face(theme), side);
}

void SyllableControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, true, flags, side);
}

void SyllableControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, false, flags, side);
}

void SyllableControlLook::draw_tab_content_frame(DrawContext& context,
                                                 gfx::Rect& rect,
                                                 const gfx::Color& /*base*/,
                                                 BorderFlags borders) const {
  // The side left open belongs to the bar, whose last row of pixels lies in
  // the rectangle: it stays.
  draw_face(context.canvas,
            inset_sides(rect, line_width, ngui::look::all_borders & ~borders),
            page_face(theme_of(context.palette)), borders);
  rect = inset_sides(rect, field_inset, borders);
}

std::optional<gfx::Color> SyllableControlLook::tab_background(
    const Palette& palette) const {
  // that of windows
  return theme_of(palette).paper;
}

// --- Frames and separators ---

void SyllableControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      BorderStyle border_style,
                                      ControlStateFlags /*flags*/,
                                      BorderFlags borders) const {
  // a single line, or a groove as the original's separators have it
  const Theme theme = theme_of(context.palette);
  if (border_style == BorderStyle::plain) {
    draw_lines(context.canvas, rect, theme.shadow, borders);
  } else if (border_style == BorderStyle::fancy) {
    draw_groove(context.canvas, rect, theme, borders);
  }
}

void SyllableControlLook::draw_raised_border(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags /*flags*/,
                                             BorderFlags borders) const {
  const Theme theme = theme_of(context.palette);
  draw_edges(context.canvas, rect, raised_face(theme, theme.paper), borders);
}

void SyllableControlLook::draw_group_frame(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           BorderFlags borders) const {
  // widgets::GroupBox as a separator draws one side
  const bool whole = borders == ngui::look::all_borders;
  gfx::Rect line = rect;
  draw_groove(context.canvas, line, theme_of(context.palette), borders);
  rect = inset_sides(rect, whole ? group_inset : line_width, borders);
}

void SyllableControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        layout::Orientation /*orientation*/,
                                        ControlStateFlags /*flags*/,
                                        BorderFlags /*borders*/) const {
  const Theme theme = theme_of(context.palette);
  fill(context.canvas, rect, theme.paper);
  // a groove as wide as the splitter
  const bool upright = rect.height() > rect.width();
  gfx::Rect inside = rect;
  draw_halves(context.canvas, inside, theme.shadow, theme.light,
              upright ? BorderFlags(Border::left) | Border::right
                      : BorderFlags(Border::top) | Border::bottom);
}

void SyllableControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  Face face = sunken_face(theme, theme.list);
  if (shows_focus(flags)) {
    face.inner_first = face.inner_last = focus_green;
  }
  // the bars and the corner between them are drawn later
  draw_face(context.canvas, rect, face, borders);
  rect = inset_sides(rect, field_inset, borders);
}

// --- Scroll bars ---

float SyllableControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool SyllableControlLook::has_scroll_bar_arrows() const { return true; }

void SyllableControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const bool upright = orientation == layout::Orientation::vertical;
  // it has lines at its sides only
  gfx::Rect lane = rect;
  draw_halves(context.canvas, lane, theme.edge, theme.soft,
              upright ? BorderFlags(Border::left) | Border::right
                      : BorderFlags(Border::top) | Border::bottom);
  fill(context.canvas, lane, theme.lane);
  if (!flags.has(ControlState::disabled)) {
    return;
  }
  // with nothing to scroll the thumb takes all the room between the buttons
  draw_thumb(context.canvas,
             upright ? rect.inset_by_copy(line_width, scroll_bar_size)
                     : rect.inset_by_copy(scroll_bar_size, line_width),
             theme, orientation);
}

void SyllableControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void SyllableControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the whole bar
}

void SyllableControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  // as wide as the bar, and up to its end: NewGUI leaves out a line around both
  gfx::Rect place = rect;
  if (orientation == layout::Orientation::vertical) {
    const bool first = direction == ArrowDirection::up;
    place = {rect.x0 - line_width, rect.y0 - (first ? line_width : 0),
             rect.x1 + line_width, rect.y1 + (first ? 0 : line_width)};
  } else {
    const bool first = direction == ArrowDirection::left;
    place = {rect.x0 - (first ? line_width : 0), rect.y0 - line_width,
             rect.x1 + (first ? 0 : line_width), rect.y1 + line_width};
  }
  // the arrow stays black where there is nothing to scroll
  const Theme theme = theme_of(context.palette);
  draw_plate(context.canvas, place, theme, theme.paper,
             down && !flags.has(ControlState::disabled));
  draw_arrow(context.canvas, place, direction, theme.ink, 1);
}

void SyllableControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation,
    KnobStyle /*knob_style*/) const {
  if (flags.has(ControlState::disabled) || !has_area(rect)) {
    return;
  }
  draw_thumb(context.canvas, rect, theme_of(context.palette), orientation);
}

}  // namespace syllablelook::details
