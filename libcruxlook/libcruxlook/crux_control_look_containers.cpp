// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcruxlook/private/crux_colors.hpp>
#include <libcruxlook/private/crux_control_look.hpp>
#include <libcruxlook/private/crux_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

// The look Crux's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/crux-look.md.

namespace cruxlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
// the page's black line and the one inside it, which lie in the bar
constexpr float page_lines = 2;
// how much lower the tabs are that are not chosen
constexpr float tab_gap = 2;
// the lines inside the page's black one, above and at the left and the others
constexpr std::uint8_t page_light = 0xFF;
constexpr std::uint8_t page_dark = 0x9B;

// --- Groups: the line, and room for the content ---
constexpr float group_inset = 4;

// --- Progress bars and scroll bars, with their lines ---
constexpr float bar_height = 20;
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

// The strip of \a rect that lies \a from to \a to pixels from its side \a side.
gfx::Rect strip(const gfx::Rect& rect, Border side, float from, float to) {
  switch (side) {
    case Border::top:
      return {rect.x0, rect.y0 + from, rect.x1, rect.y0 + to};
    case Border::bottom:
      return {rect.x0, rect.y1 - to, rect.x1, rect.y1 - from};
    case Border::left:
      return {rect.x0 + from, rect.y0, rect.x0 + to, rect.y1};
    case Border::right:
      return {rect.x1 - to, rect.y0, rect.x1 - from, rect.y1};
  }
  return rect;
}

// A shade along the side \a side of \a area, from the gray \a edge at that side
// to \a inside, \a depth pixels wide.
void fill_fade(gfx::Canvas& canvas, const Theme& theme, const gfx::Rect& area,
               Border side, float depth, std::uint8_t edge,
               std::uint8_t inside) {
  const bool level = side == Border::top || side == Border::bottom;
  const float room = level ? area.height() : area.width();
  const gfx::Rect place = strip(area, side, 0, std::min(depth, room));
  const bool ends = side == Border::bottom || side == Border::right;
  if (has_area(place)) {
    fill(canvas, place,
         gradient(place, metal(theme, ends ? inside : edge),
                  metal(theme, ends ? edge : inside),
                  level ? layout::Orientation::horizontal
                        : layout::Orientation::vertical));
  }
}

// A tab: a box that is open to its page, on whose line the others stand.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              bool chosen, ControlStateFlags flags) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const Border page = page_side(side);
  const BorderFlags open = ngui::look::all_borders & ~BorderFlags(page);
  const bool level = side == Border::top || side == Border::bottom;
  // tabs below or at the right of their page get darker outwards
  const bool below = side == Border::bottom || side == Border::right;
  const Border before = level ? Border::left : Border::top;
  const Border after = level ? Border::right : Border::bottom;
  const gfx::Rect tab =
      chosen ? rect
             : inset_sides(inset_sides(rect, tab_gap, side), page_lines, page);
  const gfx::Rect inside = inset_sides(tab, line_width, open);
  if (!has_area(inside)) {
    return;
  }
  constexpr float depth = 8;
  gfx::Rect edge = inside;
  if (chosen) {
    constexpr std::uint8_t light = 0xFF;
    constexpr std::uint8_t near = 0xC7;
    constexpr std::uint8_t dark = 0x9F;
    fill(canvas, inside, theme.paper);
    fill_fade(canvas, theme, inside, side, depth, below ? 0x98 : light,
              measured_paper);
    draw_lines(canvas, edge, metal(theme, dark), after);
    draw_lines(canvas, edge, metal(theme, near), after);
    draw_lines(canvas, edge, metal(theme, light), before);
  } else {
    constexpr std::uint8_t face = 0x9C;
    constexpr std::uint8_t light = 0xA8;
    constexpr std::uint8_t dark = 0x87;
    constexpr float foot = 4;
    fill(canvas, inside, metal(theme, face));
    fill_fade(canvas, theme, inside, side, depth, below ? 0x66 : 0xCE, face);
    // above, the page shades them; below, it throws a shadow on them
    if (below) {
      constexpr std::uint8_t half = 0x84;
      fill_fade(canvas, theme, inside, page, depth, 0x6C, face);
      fill_fade(canvas, theme, inside, page, foot, 0x3B, half);
    } else {
      fill_fade(canvas, theme, inside, page, foot, 0x82, face);
    }
    draw_lines(canvas, edge, metal(theme, dark), after);
    draw_lines(canvas, edge, metal(theme, light), before);
  }
  draw_rail(canvas, tab, shadow(1), open);
  if (shows_focus(flags)) {
    // GTK marks no tab
    gfx::Rect mark = inset_sides(rect, control_inset, ngui::look::all_borders);
    draw_lines(canvas, mark, theme.accent);
  }
}

// Two dark grooves across the middle of a thumb.
void draw_grooves(gfx::Canvas& canvas, const gfx::Rect& rect, bool upright) {
  constexpr float period = 4;
  constexpr float length = 2 * period;
  const float room = upright ? rect.height() : rect.width();
  if (room < 2 * length) {
    return;
  }
  const float start =
      (upright ? rect.y0 : rect.x0) + std::floor((room - length) / 2);
  const auto line = [&](float at, const gfx::Color& color) {
    fill(canvas,
         upright ? gfx::Rect{rect.x0, at, rect.x1, at + line_width}
                 : gfx::Rect{at, rect.y0, at + line_width, rect.y1},
         color);
  };
  constexpr float beside = 0.27F;
  constexpr float deep = 0.7F;
  constexpr float light = 0.2F;
  for (const float at : {start, start + period}) {
    line(at, shadow(beside));
    line(at + 1, shadow(deep));
    line(at + 2, shadow(beside));
    line(at + 3, hex(0xFFFFFF, light));
  }
}

// The thumb of a scroll bar with its line.
void draw_scroll_thumb(DrawContext& context, const gfx::Rect& rect, bool hot,
                       layout::Orientation orientation) {
  const gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
  if (!has_area(inside)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const bool upright = orientation == layout::Orientation::vertical;
  gfx::Rect line = rect;
  draw_lines(canvas, line, shadow(1));
  // under the mouse every tone is about a third lighter
  constexpr Tones rest{
      .light = 1.34F, .from = 1.09F, .to = 0.83F, .dark = 0.54F};
  constexpr Tones lit{.light = 1.8F, .from = 1.53F, .to = 1.1F, .dark = 0.72F};
  draw_colored_bar(canvas, theme.accent, inside, hot ? lit : rest, orientation);
  // its ends
  constexpr float light = 0.25F;
  constexpr float dark = 0.25F;
  gfx::Rect end = inside;
  draw_lines(canvas, end, hex(0xFFFFFF, light),
             upright ? Border::top : Border::left);
  draw_lines(canvas, end, shadow(dark),
             upright ? Border::bottom : Border::right);
  draw_grooves(canvas, inside, upright);
}

// The two rails of a scroll bar in \a inside, with a groove between them.
void draw_rails(gfx::Canvas& canvas, const Theme& theme,
                const gfx::Rect& inside, bool upright) {
  // from the left or from above
  constexpr auto rails = std::to_array<std::uint8_t>(
      {0xD3, 0xB6, 0xB6, 0x83, 0x55, 0x65, 0x75, 0xC7, 0xB3, 0xB3, 0x83});
  const Border side = upright ? Border::left : Border::top;
  float at = 0;
  const float room = upright ? inside.width() : inside.height();
  for (const std::uint8_t each : rails) {
    if (at + line_width > room) {
      break;
    }
    fill(canvas, strip(inside, side, at, at + line_width), metal(theme, each));
    at += line_width;
  }
}

// The shadow a scroll bar's buttons throw on its rails, which begin \a button
// from both ends of \a inside.
void shade_ends(gfx::Canvas& canvas, const gfx::Rect& inside, float button,
                bool upright) {
  constexpr float shaded = 14;
  constexpr float strong = 0.55F;
  for (const Border end : {upright ? Border::top : Border::left,
                           upright ? Border::bottom : Border::right}) {
    const gfx::Rect lane = inset_sides(inside, button, end);
    const gfx::Rect place = strip(lane, end, 0, shaded);
    if (has_area(lane) && has_area(place)) {
      const bool first = end == Border::top || end == Border::left;
      canvas.save();
      canvas.clip_rect(inside);
      fill(canvas, place,
           gradient(place, shadow(first ? strong : 0),
                    shadow(first ? 0 : strong),
                    upright ? layout::Orientation::horizontal
                            : layout::Orientation::vertical));
      canvas.restore();
    }
  }
}

}  // namespace

// --- Progress bars ---

void CruxControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      const gfx::Color& bar_color,
                                      float progress_position) const {
  // a groove sunk into the window, and in it a bar in the application's color
  const gfx::Rect bar =
      band_of(rect, bar_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  constexpr std::uint8_t dark = 0xAD;
  constexpr std::uint8_t light = 0xE7;
  gfx::Rect inside = bar;
  draw_lines(canvas, inside, metal(theme, light), lower);
  draw_lines(canvas, inside, metal(theme, dark), upper);
  draw_lines(canvas, inside, shadow(1));
  if (!has_area(inside)) {
    return;
  }
  draw_plate(canvas, theme, inside, groove_plate);
  gfx::Rect done = inside;
  done.x1 = std::min(std::floor(progress_position), done.x1);
  if (!has_area(done)) {
    return;
  }
  draw_colored_bar(canvas, bar_color, done, bar_tones);
  // lighter at its left end, darker in three steps at the right one, where a
  // line ends it before it is full
  if (done.x1 < inside.x1) {
    draw_lines(canvas, done, shadow(1), Border::right);
  }
  constexpr float left_light = 0.3F;
  draw_lines(canvas, done, hex(0xFFFFFF, left_light), Border::left);
  constexpr float beside_light = 0.05F;
  draw_lines(canvas, done, hex(0xFFFFFF, beside_light), Border::left);
  constexpr std::array<float, 3> steps{0.38F, 0.22F, 0.1F};
  for (const float each : steps) {
    draw_lines(canvas, done, shadow(each), Border::right);
  }
}

// --- Tabs ---

void CruxControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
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
  // the edge of the page lies in the bar
  gfx::Rect page = rect;
  const Border beside = page_side(side);
  const bool lit = side == Border::top || side == Border::left;
  draw_lines(context.canvas, page, metal(theme, lit ? page_light : page_dark),
             beside);
  draw_lines(context.canvas, page, shadow(1), beside);
}

void CruxControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, flags);
}

void CruxControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false, flags);
}

void CruxControlLook::draw_tab_content_frame(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             BorderFlags borders) const {
  // The side left open belongs to the bar, whose last row of pixels lies in
  // the rectangle: it stays.
  const Theme theme = theme_of(context.palette);
  fill(context.canvas,
       inset_sides(rect, line_width, ngui::look::all_borders & ~borders),
       theme.paper);
  // light inside at the left and above, a shade at the right and below
  draw_lines(context.canvas, rect, shadow(1), borders);
  gfx::Rect edge = rect;
  draw_lines(context.canvas, edge, metal(theme, page_dark), borders & lower);
  draw_lines(context.canvas, edge, metal(theme, page_light), borders & upper);
}

std::optional<gfx::Color> CruxControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void CruxControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                  const gfx::Color& /*base*/,
                                  BorderStyle border_style,
                                  ControlStateFlags /*flags*/,
                                  BorderFlags borders) const {
  if (border_style != BorderStyle::none) {
    draw_lines(context.canvas, rect, shadow(1), borders);
  }
}

void CruxControlLook::draw_raised_border(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags /*flags*/,
                                         BorderFlags borders) const {
  draw_lines(context.canvas, rect, shadow(1), borders);
}

void CruxControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       BorderFlags borders) const {
  const bool whole = borders == ngui::look::all_borders;
  if (has_area(rect)) {
    gfx::Rect line = rect;
    draw_etched_lines(context.canvas, theme_of(context.palette), line, borders);
  }
  // widgets::GroupBox as a separator draws one side
  rect = inset_sides(rect, whole ? group_inset : 2 * line_width, borders);
}

void CruxControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& base,
                                    layout::Orientation orientation,
                                    ControlStateFlags /*flags*/,
                                    BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  // layout::Orientation::horizontal: the views lie beside each other
  const bool upright = orientation == layout::Orientation::horizontal;
  const BorderFlags sides = upright ? left_and_right : top_and_bottom;
  fill(canvas, rect, base);
  // light before it and a shade behind it, where there is room
  constexpr float wide = 9;
  gfx::Rect bar = rect;
  if ((upright ? rect.width() : rect.height()) >= wide) {
    constexpr std::uint8_t light = 0xFF;
    constexpr std::uint8_t dark = 0x9B;
    draw_lines(canvas, bar, metal(theme, light), sides & upper);
    draw_lines(canvas, bar, metal(theme, dark), sides & lower);
  }
  draw_lines(canvas, bar, shadow(1), sides);
  if (!has_area(bar)) {
    return;
  }
  constexpr std::uint8_t from = 0xEE;
  constexpr std::uint8_t to = 0xA9;
  fill(canvas, bar, gradient(bar, metal(theme, from), metal(theme, to)));
  // five dark pixels with a light one behind each
  constexpr float length = 10;
  constexpr float period = 2;
  const gfx::Rect dots = box_in(bar, upright ? gfx::Size{line_width, length}
                                             : gfx::Size{length, line_width});
  if ((upright ? dots.height() : dots.width()) < length) {
    return;
  }
  constexpr std::uint8_t dot = 0x9B;
  constexpr std::uint8_t beside = 0xFF;
  constexpr int pairs = 5;
  for (int i = 0; i < pairs; i++) {
    const float at = static_cast<float>(i) * period;
    const gfx::Rect pixel{dots.x0, dots.y0, dots.x0 + line_width,
                          dots.y0 + line_width};
    const auto moved = [&](float by) {
      return upright ? pixel.offset_by_copy(0, by)
                     : pixel.offset_by_copy(by, 0);
    };
    fill(canvas, moved(at), metal(theme, dot));
    fill(canvas, moved(at + 1), metal(theme, beside));
  }
}

void CruxControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // The content begins beside the line, so that the focus cannot make it wider:
  // it gets the accent.
  draw_lines(context.canvas, rect,
             shows_focus(flags) ? theme_of(context.palette).accent : shadow(1),
             borders);
}

// --- Scroll bars ---

float CruxControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool CruxControlLook::has_scroll_bar_arrows() const { return true; }

void CruxControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const bool upright = orientation == layout::Orientation::vertical;
  constexpr std::uint8_t outer = 0x93;
  fill(canvas, rect, theme.paper);
  gfx::Rect edge = rect;
  draw_lines(canvas, edge, metal(theme, outer), upper);
  gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
  draw_lines(canvas, inside, shadow(1));
  if (!has_area(inside)) {
    return;
  }
  draw_rails(canvas, theme, inside, upright);
  // as long as the bar is wide, with one line for both
  const float button = (upright ? rect.width() : rect.height()) - line_width;
  if (flags.has(ControlState::disabled)) {
    // with nothing to scroll the thumb takes all between the buttons
    draw_scroll_thumb(
        context,
        upright
            ? gfx::Rect{edge.x0, rect.y0 + button - line_width,
                        rect.x1 - line_width, rect.y1 - button + line_width}
            : gfx::Rect{rect.x0 + button - line_width, edge.y0,
                        rect.x1 - button + line_width, rect.y1 - line_width},
        false, orientation);
    return;
  }
  shade_ends(canvas, inside, button - (2 * line_width), upright);
}

void CruxControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void CruxControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the groove
}

void CruxControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  // they stay as they are while there is nothing to scroll
  const bool off = flags.has(ControlState::disabled);
  // like the bar's rails they get darker across the bar
  struct Face {
    std::uint8_t light = 0;
    std::uint8_t from = 0;
    std::uint8_t to = 0;
    std::uint8_t dark = 0;
  };
  constexpr Face rest{.light = 0xE4, .from = 0xE3, .to = 0xA6, .dark = 0xA4};
  constexpr Face hot{.light = 0xFF, .from = 0xFF, .to = 0xE0, .dark = 0xDA};
  // the theme has nothing for this
  constexpr Face held{.light = 0xB4, .from = 0xB2, .to = 0x88, .dark = 0x86};
  const Face* face = &rest;
  if (down && !off) {
    face = &held;
  } else if (flags.has(ControlState::hover) && !off) {
    face = &hot;
  }
  gfx::Rect button = rect;
  draw_lines(canvas, button, shadow(1));
  if (!has_area(button)) {
    return;
  }
  const bool upright = orientation == layout::Orientation::vertical;
  fill(canvas, button,
       gradient(button, metal(theme, face->from), metal(theme, face->to),
                upright ? layout::Orientation::vertical
                        : layout::Orientation::horizontal));
  gfx::Rect edge = button;
  if (upright) {
    draw_lines(canvas, edge, metal(theme, face->light), Border::left);
    draw_lines(canvas, edge, metal(theme, face->dark), Border::right);
  }
  // above a light line and below a dark one, whichever way the bar goes
  constexpr float light = 0.6F;
  constexpr float dark = 0.27F;
  edge = button;
  draw_lines(canvas, edge, hex(0xFFFFFF, theme.dark ? light / 8 : light),
             Border::top);
  draw_lines(canvas, edge, shadow(dark), Border::bottom);
  constexpr float side = 6;
  constexpr float depth = 6;
  draw_arrow(canvas, rect, direction, theme.ink, side, depth);
}

void CruxControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags,
                                            layout::Orientation orientation,
                                            KnobStyle /*knob_style*/) const {
  if (flags.has(ControlState::disabled) || !has_area(rect)) {
    return;
  }
  // NewGUI says that it is on while it is held
  draw_scroll_thumb(context, rect,
                    flags.has_any(ControlState::hover | ControlState::clicked |
                                  ControlState::activated),
                    orientation);
}

}  // namespace cruxlook::details
