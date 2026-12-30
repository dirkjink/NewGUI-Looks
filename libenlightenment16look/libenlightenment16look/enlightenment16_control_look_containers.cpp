// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenment16look/private/enlightenment16_colors.hpp>
#include <libenlightenment16look/private/enlightenment16_control_look.hpp>
#include <libenlightenment16look/private/enlightenment16_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

// The look Enlightenment 0.16's tabs, frames, separators, scroll bars and
// progress bars. All sizes and colors: docs/enlightenment16-look.md.

namespace enlightenment16look::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Groups: the line, and room for the content ---
constexpr float group_inset = control_inset;

// --- Progress bars and scroll bars, with their lines ---
constexpr float bar_height = 12;
constexpr float scroll_bar_size = 15;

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

// Where a tab stands in its row.
struct Place {
  bool first = false;
  bool last = false;
};

// A tab at \a side of its page: a surface that shares its line with the next
// one, over whose first pixel it lies. The outer corners of the row are those
// of a window.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              const Place& place, bool chosen, ControlStateFlags flags) {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  const Theme theme = theme_of(palette);
  const bool level = side == Border::top || side == Border::bottom;
  const BorderFlags near = level ? Border::left : Border::top;
  const BorderFlags far = level ? Border::right : Border::bottom;
  BorderFlags square = page_side(side);
  if (!place.first) {
    square |= near;
  }
  if (!place.last) {
    square |= far;
  }
  Ends face = face_of(theme);
  if (chosen) {
    face = accent_of(palette).title;
  } else if (flags.has(ControlState::hover)) {
    face = accent_of(palette).face;
  }
  draw_box(context.canvas, rect, {.corner = window_corner, .square = square},
           theme, face);
  if (shows_focus(flags)) {
    // clear of the round corners
    constexpr float focus_inset = 3;
    gfx::Rect inside = rect.inset_by_copy(focus_inset, focus_inset);
    draw_lines(context.canvas, inside, focus_color_of(palette));
  }
}

}  // namespace

// --- Progress bars ---

void Enlightenment16ControlLook::draw_status_bar(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    const gfx::Color& bar_color, float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, bar_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  // the groove of a slider, with the color of a scroll bar's lane
  draw_box(canvas, bar, {.corner = thumb_corner}, theme,
           turned(face_of(theme)));
  const gfx::Rect inside = bar.inset_by_copy(line_width, line_width);
  const float end = std::min(progress_position, inside.x1);
  if (end > inside.x0) {
    const gfx::Paint paint = gradient(inside, ends_of(bar_color));
    canvas.save();
    canvas.clip_rect({bar.x0, bar.y0, end, bar.y1});
    draw_shape(canvas, bar, {.corner = thumb_corner}, theme.line, &paint);
    canvas.restore();
    if (end < inside.x1) {
      fill(canvas, {end, inside.y0, end + line_width, inside.y1}, theme.line);
    }
  }
}

// --- Tabs ---

void Enlightenment16ControlLook::draw_tab_frame(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/,
    BorderStyle /*border_style*/, Border side) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  fill(context.canvas, rect, theme.paper);
  // the line of the page lies in the bar
  gfx::Rect edge = rect;
  draw_lines(context.canvas, edge, theme.line, page_side(side));
}

void Enlightenment16ControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t index, std::int32_t /*selected*/, std::int32_t first,
    std::int32_t last) const {
  draw_tab(context, rect, side,
           {.first = index == first, .last = index == last}, true, flags);
}

void Enlightenment16ControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t index, std::int32_t /*selected*/, std::int32_t first,
    std::int32_t last) const {
  draw_tab(context, rect, side,
           {.first = index == first, .last = index == last}, false, flags);
}

void Enlightenment16ControlLook::draw_tab_content_frame(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    BorderFlags borders) const {
  // The side left open belongs to the bar, whose last row of pixels lies in
  // the rectangle: it stays.
  const Theme theme = theme_of(context.palette);
  fill(context.canvas,
       inset_sides(rect, line_width, ngui::look::all_borders & ~borders),
       theme.paper);
  gfx::Rect edge = rect;
  draw_lines(context.canvas, edge, theme.line, borders);
  rect = inset_sides(rect, field_inset, borders);
}

std::optional<gfx::Color> Enlightenment16ControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void Enlightenment16ControlLook::draw_border(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             BorderStyle border_style,
                                             ControlStateFlags /*flags*/,
                                             BorderFlags borders) const {
  if (border_style != BorderStyle::none) {
    draw_lines(context.canvas, rect, theme_of(context.palette).rule, borders);
  }
}

void Enlightenment16ControlLook::draw_raised_border(DrawContext& context,
                                                    gfx::Rect& rect,
                                                    const gfx::Color& /*base*/,
                                                    ControlStateFlags /*flags*/,
                                                    BorderFlags borders) const {
  draw_lines(context.canvas, rect, theme_of(context.palette).line, borders);
}

void Enlightenment16ControlLook::draw_group_frame(DrawContext& context,
                                                  gfx::Rect& rect,
                                                  const gfx::Color& /*base*/,
                                                  BorderFlags borders) const {
  // hollow, as the frame around a preview in the original's settings
  const Theme theme = theme_of(context.palette);
  constexpr BorderFlags dark = BorderFlags(Border::left) | Border::top;
  constexpr BorderFlags light = BorderFlags(Border::right) | Border::bottom;
  gfx::Rect edge = rect;
  draw_lines(context.canvas, edge, theme.rule, borders & dark);
  draw_lines(context.canvas, edge, theme.soft_rule, borders & light);
  // widgets::GroupBox as a separator draws one side
  rect = inset_sides(
      rect, borders == ngui::look::all_borders ? group_inset : line_width,
      borders);
}

void Enlightenment16ControlLook::draw_splitter(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    layout::Orientation /*orientation*/, ControlStateFlags /*flags*/,
    BorderFlags /*borders*/) const {
  // the bar below a window, with a line on either side
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  constexpr BorderFlags sides = BorderFlags(Border::left) | Border::right;
  constexpr BorderFlags ends = BorderFlags(Border::top) | Border::bottom;
  const gfx::Paint paint{.color = theme.bar};
  draw_shape(context.canvas, rect,
             {.corner = button_corner,
              .borders = rect.height() > rect.width() ? sides : ends},
             theme.line, &paint);
}

void Enlightenment16ControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // with the focus the line itself has the color of that
  draw_lines(context.canvas, rect,
             shows_focus(flags) ? focus_color_of(context.palette)
                                : theme_of(context.palette).line,
             borders);
}

// --- Scroll bars ---

float Enlightenment16ControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool Enlightenment16ControlLook::has_scroll_bar_arrows() const { return true; }

void Enlightenment16ControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  // a blue lane; with nothing to scroll it is empty
  const gfx::Paint paint =
      flags.has(ControlState::disabled)
          ? gfx::Paint{.color = theme.paper}
          : gradient(rect.inset_by_copy(line_width, line_width),
                     ends_of(accent_of(context.palette).base),
                     orientation == layout::Orientation::horizontal);
  draw_shape(context.canvas, rect, {.corner = {}}, theme.line, &paint);
}

void Enlightenment16ControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void Enlightenment16ControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the whole bar
}

void Enlightenment16ControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  // with nothing to scroll there are no buttons
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  // its line toward the handle; the others are those of the bar
  const auto side = [direction] {
    switch (direction) {
      case ArrowDirection::left:
        return Border::right;
      case ArrowDirection::right:
        return Border::left;
      case ArrowDirection::up:
        return Border::bottom;
      default:
        return Border::top;
    }
  }();
  const Theme theme = theme_of(context.palette);
  const Accent accent = accent_of(context.palette);
  const bool blue = down || flags.has(ControlState::hover);
  const Ends lit = down ? accent.held : accent.face;
  draw_box(context.canvas, rect, {.corner = {}, .borders = side}, theme,
           blue ? lit : face_of(theme));
  draw_arrow(context.canvas, inset_sides(rect, line_width, side), direction,
             blue ? accent.text : theme.ink, 1);
}

void Enlightenment16ControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation,
    KnobStyle /*knob_style*/) const {
  if (!flags.has(ControlState::disabled) && has_area(rect)) {
    // it is the same under the mouse and held; the lines beside it are those
    // of the bar
    const Theme theme = theme_of(context.palette);
    constexpr BorderFlags upright = BorderFlags(Border::top) | Border::bottom;
    constexpr BorderFlags level = BorderFlags(Border::left) | Border::right;
    const gfx::Paint paint{.color = theme.dark ? theme.top : theme.paper};
    draw_shape(
        context.canvas, rect,
        {.corner = {},
         .borders =
             orientation == layout::Orientation::vertical ? upright : level},
        theme.line, &paint);
  }
}

}  // namespace enlightenment16look::details
