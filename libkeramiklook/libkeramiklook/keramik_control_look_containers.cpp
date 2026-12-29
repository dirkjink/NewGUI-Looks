// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkeramiklook/private/keramik_colors.hpp>
#include <libkeramiklook/private/keramik_control_look.hpp>
#include <libkeramiklook/private/keramik_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

// The look Keramik's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/keramik-look.md.

namespace keramiklook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
// the page's line, which lies in the bar
constexpr float page_top = 1;
// how much lower the tabs are that are not chosen
constexpr float tab_gap = 3;
// the dots of the focus, from the tab's edge
constexpr float tab_focus_inset = 4;

// --- Groups: the lines, and room that NewGUI's controls do without ---
constexpr float group_inset = 3;

// --- Progress bars ---
constexpr float bar_height = 23;

// --- Scroll bars ---
constexpr float scroll_bar_size = 16;
// the line around its buttons, and the one around its thumb
constexpr Tone bar_line{.color = 0.51F, .white = 0.01F};
constexpr Tone thumb_line{.color = 0.36F, .white = 0.21F};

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

// Turns what is drawn for a tab above its page to the side of \a bar at which
// the tabs stand. `x` goes along the bar and `y` towards the page.
struct TabSpace {
  gfx::Rect bar;
  Border side;

  [[nodiscard]] bool upright() const {
    return side == Border::left || side == Border::right;
  }

  [[nodiscard]] float length() const {
    return upright() ? bar.height() : bar.width();
  }

  [[nodiscard]] float depth() const {
    return upright() ? bar.width() : bar.height();
  }

  [[nodiscard]] gfx::Point point(gfx::Point at) const {
    switch (side) {
      case Border::top:
        return {bar.x0 + at.x, bar.y0 + at.y};
      case Border::bottom:
        return {bar.x0 + at.x, bar.y1 - at.y};
      case Border::left:
        return {bar.x0 + at.y, bar.y0 + at.x};
      case Border::right:
        return {bar.x1 - at.y, bar.y0 + at.x};
    }
    return at;
  }

  [[nodiscard]] gfx::Rect rect(const gfx::Rect& of) const {
    const gfx::Point a = point({of.x0, of.y0});
    const gfx::Point b = point({of.x1, of.y1});
    return {std::min(a.x, b.x), std::min(a.y, b.y), std::max(a.x, b.x),
            std::max(a.y, b.y)};
  }
};

// The color of the line of a page at \a side: light where the light comes from.
gfx::Color page_line(const Theme& theme, Border side) {
  return side == Border::top || side == Border::left ? light_line(theme)
                                                     : edge_color(theme);
}

// A tab: a box whose two outer corners are round. The chosen one is higher and
// opens into the page. \a near and \a far say whether it has a line at its
// sides: two tabs share one.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              bool chosen, bool near, bool far, ControlStateFlags flags) {
  const TabSpace space{.bar = rect, .side = side};
  const float top = chosen ? 0 : tab_gap;
  if (!has_area(rect) || space.length() <= 2 * corner_radius ||
      space.depth() <= top + corner_radius + page_top) {
    return;
  }
  constexpr float line = 0.38F;
  constexpr float chosen_line = 0.27F;
  constexpr float chosen_side = 0.51F;
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  // the chosen one covers the line of the page
  const float end = space.depth() - (chosen ? 0 : page_top);
  gfx::Rect box = space.rect({0, top, space.length(), end});
  const bool upright = space.upright();
  const Border side_near = upright ? Border::top : Border::left;
  const Border side_far = upright ? Border::bottom : Border::right;
  BorderFlags borders = side;
  if (near) {
    borders = borders | side_near;
  }
  if (far) {
    borders = borders | side_far;
  }
  const gfx::Color& color = chosen ? theme.panel : theme.button;
  fill_round(canvas, box, radii_of(borders),
             {.color = times(color, chosen ? chosen_side : line)});
  if (chosen) {
    fill(canvas,
         space.rect(
             {corner_radius, 0, space.length() - corner_radius, line_width}),
         times(color, chosen_line));
  }
  box = inset_sides(box, line_width, borders);
  draw_shine(canvas, box, {.color = color},
             chosen ? chosen_tab_shine : tab_shine, side,
             radii_of(borders, corner_radius - line_width));
  if (chosen) {
    // it is darker at its sides
    float at = 0;
    for (const float part : {0.02F, 0.11F, 0.11F, 0.03F}) {
      for (const Border edge : {side_near, side_far}) {
        fill(canvas,
             inset_sides(strip_of(box, edge, at, at + line_width),
                         corner_radius, side),
             hex(0x000000, part));
      }
      at += line_width;
    }
  }
  if (shows_focus(flags)) {
    draw_dotted(canvas,
                space.rect({tab_focus_inset, tab_focus_inset,
                            space.length() - tab_focus_inset,
                            space.depth() - tab_focus_inset}),
                theme.text);
  }
}

// The box of a scroll bar's part that NewGUI gave without the bar's lines at
// the sides.
gfx::Rect across_bar(const gfx::Rect& rect, layout::Orientation orientation) {
  return orientation == layout::Orientation::vertical
             ? gfx::Rect{rect.x0 - line_width, rect.y0, rect.x1 + line_width,
                         rect.y1}
             : gfx::Rect{rect.x0, rect.y0 - line_width, rect.x1,
                         rect.y1 + line_width};
}

// A thumb or button of a scroll bar: a box with a line and a surface that is
// lit from the side.
void draw_bar_part(gfx::Canvas& canvas, const gfx::Rect& rect,
                   const Glaze& glaze, const Tone& line, const Shine& shine,
                   layout::Orientation orientation) {
  fill(canvas, rect, toned(glaze, line));
  draw_shine(canvas, rect.inset_by_copy(line_width, line_width), glaze, shine,
             orientation == layout::Orientation::vertical ? Border::left
                                                          : Border::top);
}

// The lines across the middle of a scroll bar's thumb, if it is long.
void draw_grip(gfx::Canvas& canvas, const gfx::Rect& thumb,
               const gfx::Color& color, layout::Orientation orientation) {
  constexpr float smallest = 40;
  constexpr std::int32_t rows = 8;
  constexpr float period = 2;
  constexpr float darker = 0.61F;
  constexpr Tone lighter{.color = 0.68F, .white = 0.4F};
  const bool upright = orientation == layout::Orientation::vertical;
  if ((upright ? thumb.height() : thumb.width()) < smallest) {
    return;
  }
  const gfx::Rect inside = thumb.inset_by_copy(line_width, line_width);
  constexpr float length = (static_cast<float>(rows) * period) + line_width;
  const gfx::Rect grip =
      box_in(inside, upright ? gfx::Size{inside.width(), length}
                             : gfx::Size{length, inside.height()});
  fill(canvas, grip, toned(color, lighter));
  for (std::int32_t row = 0; row <= rows; row++) {
    const float at = static_cast<float>(row) * period;
    fill(canvas,
         strip_of(grip, upright ? Border::top : Border::left, at,
                  at + line_width),
         times(color, darker));
  }
}

}  // namespace

// --- Progress bars ---
void KeramikControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         const gfx::Color& bar_color,
                                         float progress_position) const {
  gfx::Rect bar = band_of(rect, scaled(bar_height, context.text),
                          layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  fill(canvas, bar, theme.panel);
  draw_sunken_lines(canvas, bar, edge_color(theme), lower_line(theme));
  // a line of the bar stays free around what is done
  const gfx::Rect room = bar.inset_by_copy(line_width, line_width);
  gfx::Rect done{room.x0, room.y0, std::min(room.x1, progress_position),
                 room.y1};
  if (!has_area(room) || !has_area(done)) {
    return;
  }
  constexpr Tone line{.color = 0.26F, .white = 0.03F};
  const gfx::Color color = over(bar_color, theme.panel);
  // its line is above and at the right only
  draw_lines(canvas, done, toned(color, line),
             BorderFlags(Border::top) | Border::right);
  draw_shine(canvas, done, {.color = color}, done_shine);
}

// --- Tabs ---

void KeramikControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags /*flags*/,
                                        BorderFlags /*borders*/,
                                        BorderStyle /*border_style*/,
                                        Border side) const {
  if (!has_area(rect)) {
    return;
  }
  // the upper line of the page lies in the bar
  const Theme theme = theme_of(context.palette);
  const Border page = page_side(side);
  fill(context.canvas, rect, theme.panel);
  fill(context.canvas, strip_of(rect, page, 0, page_top),
       page_line(theme, side));
}

void KeramikControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, true, true, flags);
}

void KeramikControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t index, std::int32_t selected, std::int32_t first,
    std::int32_t /*last*/) const {
  // the line between two tabs belongs to the chosen one or to the first of them
  draw_tab(context, rect, side, false, index == first, index + 1 != selected,
           flags);
}

void KeramikControlLook::draw_tab_content_frame(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                BorderFlags borders) const {
  if (has_area(rect)) {
    // The side left open belongs to the bar, whose last row of pixels lies in
    // the rectangle: it stays.
    const Theme theme = theme_of(context.palette);
    gfx::Rect below =
        inset_sides(rect, line_width, ngui::look::all_borders & ~borders);
    fill(context.canvas, below, theme.panel);
    draw_sunken_lines(context.canvas, below, light_line(theme),
                      edge_color(theme), borders);
  }
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> KeramikControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void KeramikControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     BorderStyle border_style,
                                     ControlStateFlags /*flags*/,
                                     BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  draw_lines(context.canvas, rect, edge_color(theme_of(context.palette)),
             borders);
}

void KeramikControlLook::draw_raised_border(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags /*flags*/,
                                            BorderFlags borders) const {
  draw_lines(context.canvas, rect, edge_color(theme_of(context.palette)),
             borders);
}

void KeramikControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          BorderFlags borders) const {
  const gfx::Color line = edge_color(theme_of(context.palette));
  // widgets::GroupBox as a separator draws one side
  if (borders != ngui::look::all_borders) {
    draw_lines(context.canvas, rect, line, borders);
    return;
  }
  // a dark line with a light one below and at the right of it
  if (has_area(rect)) {
    gfx::Rect box = rect;
    box.x1 -= line_width;
    box.y1 -= line_width;
    gfx::Rect light = box.offset_by_copy(line_width, line_width);
    draw_lines(context.canvas, light, light_line(theme_of(context.palette)));
    draw_lines(context.canvas, box, line);
  }
  rect = rect.inset_by_copy(group_inset, group_inset);
}

void KeramikControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& base,
                                       layout::Orientation orientation,
                                       ControlStateFlags /*flags*/,
                                       BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  fill(context.canvas, rect, base);
  // a light bar from end to end with a dark line around it
  constexpr float thickness = 6;
  constexpr float brighter = 1.1F;
  const Theme theme = theme_of(context.palette);
  gfx::Rect bar = band_of(rect, thickness,
                          orientation == layout::Orientation::horizontal
                              ? layout::Orientation::vertical
                              : layout::Orientation::horizontal);
  draw_box(context.canvas, bar, edge_color(theme),
           {.color = times(theme.panel, brighter)}, ngui::look::all_borders,
           line_width);
  if (has_area(bar)) {
    draw_sunken_lines(context.canvas, bar, light_line(theme),
                      disabled_color(theme));
  }
}

void KeramikControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags /*flags*/,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none || !has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  if (border_style == BorderStyle::plain) {
    draw_lines(context.canvas, rect, edge_color(theme), borders);
  } else {
    draw_sunken_lines(context.canvas, rect, edge_color(theme),
                      lower_line(theme), borders);
  }
}

// --- Scroll bars ---

float KeramikControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool KeramikControlLook::has_scroll_bar_arrows() const { return true; }

void KeramikControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  if (flags.has(ControlState::disabled)) {
    // with nothing to scroll the thumb takes the whole bar
    draw_bar_part(context.canvas, rect, {.color = theme.accent}, thumb_line,
                  bar_thumb_shine, orientation);
    draw_grip(context.canvas, rect, theme.accent, orientation);
    return;
  }
  // white between lines that shade into it
  constexpr Tone white{.color = 0.68F, .white = 0.4F};
  constexpr Shine trough{
      .first = {{{.color = 0.44F, .white = 0.26F},
                 {.color = 0.55F, .white = 0.33F}}},
      .middle = {{{.at = 0, .tone = {.color = 0.57F, .white = 0.34F}},
                  {.at = 0.35F, .tone = {.color = 0.66F, .white = 0.395F}},
                  {.at = 0.5F, .tone = white},
                  {.at = 1, .tone = white}}},
      .last = {{white, {.color = 0.47F, .white = 0.23F}}}};
  draw_shine(context.canvas, rect, {.color = theme.button}, trough,
             orientation == layout::Orientation::vertical ? Border::left
                                                          : Border::top);
}

void KeramikControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void KeramikControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew it
}

void KeramikControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  // up to the edge of the bar, and to the line of its middle
  const gfx::Rect button = rect.inset_by_copy(-line_width, -line_width);
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  const Shine& shine = down ? pressed_shine : bar_button_shine;
  draw_bar_part(context.canvas, button,
                disabled ? dull(theme.button) : Glaze{.color = theme.button},
                bar_line, shine, orientation);
  draw_stem_arrow(context.canvas, button, direction,
                  disabled ? disabled_color(theme) : theme.text);
}

void KeramikControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               layout::Orientation orientation,
                                               KnobStyle /*knob_style*/) const {
  if (flags.has(ControlState::disabled) || !has_area(rect)) {
    return;
  }
  // from edge to edge of the bar; neither the mouse nor holding it changes it
  const gfx::Rect thumb = across_bar(rect, orientation);
  const gfx::Color accent = theme_of(context.palette).accent;
  draw_bar_part(context.canvas, thumb, {.color = accent}, thumb_line,
                bar_thumb_shine, orientation);
  draw_grip(context.canvas, thumb, accent, orientation);
}

}  // namespace keramiklook::details
