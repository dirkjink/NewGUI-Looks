// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libhumanlook/private/human_colors.hpp>
#include <libhumanlook/private/human_control_look.hpp>
#include <libhumanlook/private/human_drawing.hpp>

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

// The look Human's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/human-look.md.

namespace humanlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
// the page's line, which lies in the bar
constexpr float page_top = line_width;
// the accent at the outer side of the chosen tab, beside its line
constexpr float accent_edge = 1.05F;
// how much lower the tabs are that are not chosen
constexpr float tab_gap = 2;

// --- Groups: the line, and room for the content ---
constexpr float group_inset = 4;

// --- Progress bars and scroll bars, with their lines ---
constexpr float bar_height = 20;
constexpr float scroll_bar_size = 15;
constexpr float scroll_arrow = 7;
constexpr float scroll_thumb_end = 5;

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
  // from the outer side to the page
  const auto lit = [&](const gfx::Rect& area, std::array<float, 4> factors,
                       float middle) {
    if (side == Border::bottom || side == Border::right) {
      std::ranges::reverse(factors);
      middle = 1 - middle;
    }
    return glossy(
        area, gloss_of(theme.paper, factors),
        level ? layout::Orientation::horizontal : layout::Orientation::vertical,
        middle);
  };
  const gfx::Paint line{.color = shade(theme.paper, factor::line)};
  if (chosen) {
    // it replaces the page's line, and its outer side has the accent
    constexpr std::array<float, 4> factors{1.04F, 1.022F, 1.02F, 1.002F};
    constexpr float half = 0.5F;
    const gfx::Rect inside = inset_sides(rect, line_width, open);
    draw_box(canvas, rect, corner_radius, lit(inside, factors, half), line,
             open);
    canvas.save();
    canvas.clip_rect(strip(rect, side, 0, 2 * line_width));
    draw_box(canvas, rect, corner_radius,
             {.color = shade(theme.accent, accent_edge)},
             {.color = shade(theme.accent, factor::accent_line)}, open);
    canvas.restore();
  } else {
    const gfx::Rect tab =
        inset_sides(inset_sides(rect, tab_gap, side), page_top, page);
    constexpr std::array<float, 4> factors{0.977F, 0.885F, 0.885F, 0.95F};
    // it is darkest at two thirds
    constexpr float dark_at = 0.67F;
    const gfx::Rect inside = inset_sides(tab, line_width, open);
    draw_box(canvas, tab, corner_radius, lit(inside, factors, dark_at), line,
             open);
    constexpr float light = 0.25F;
    const Border before = level ? Border::left : Border::top;
    fill(canvas,
         inset_sides(strip(inside, before, 0, line_width), corner_radius, side),
         gleam(theme, light));
  }
  if (shows_focus(flags)) {
    draw_dotted(canvas,
                inset_sides(rect, control_inset, ngui::look::all_borders),
                theme.ink);
  }
}

}  // namespace

// --- Progress bars ---

void HumanControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       const gfx::Color& bar_color,
                                       float progress_position) const {
  // a groove, and in it a box in the application's color
  const gfx::Rect bar =
      band_of(rect, bar_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  constexpr float radius = 2;
  draw_relief(canvas, theme, bar, Relief::raised, radius);
  const gfx::Rect box = bar.inset_by_copy(margin, margin);
  const gfx::Rect inside = box.inset_by_copy(line_width, line_width);
  constexpr std::array<float, 4> empty{1.042F, 1.02F, 0.98F, 1};
  constexpr std::array<float, 4> filled{1.54F, 1.32F, 1.04F, 1.06F};
  draw_box(canvas, box, radius, glossy(inside, gloss_of(theme.paper, empty)),
           {.color = shade(theme.paper, factor::button_line)});
  if (!has_area(inside)) {
    return;
  }
  gfx::Rect done = inside;
  done.x1 = std::min(std::floor(progress_position), done.x1);
  fill(canvas, done, glossy(done, gloss_of(bar_color, filled)));
  // a reflection near the bottom
  const float bottom = inside.y1;
  float at = 0;
  constexpr std::array<float, 4> reflection{0.1F, 0.3F, 0.48F, 0.12F};
  for (const float each : reflection) {
    fill(canvas,
         gfx::Rect{inside.x0, std::max(inside.y0, bottom - at - line_width),
                   inside.x1, bottom - at},
         gleam(theme, each));
    at += line_width;
  }
  // blocks: a dark and a light line between them; a view's size is not bounded,
  // a screen's is
  constexpr float block = 16;
  constexpr float longest = 8192;
  constexpr float cut = 0.1F;
  constexpr float light = 0.25F;
  const float end = std::min(inside.x1, inside.x0 + longest);
  for (float x = inside.x0 + block - 2; x + 1 < end; x += block) {
    const gfx::Rect gap{x, inside.y0, x + (2 * line_width), inside.y1};
    fill(canvas, gfx::Rect{gap.x0, gap.y0, gap.x0 + line_width, gap.y1},
         shadow(cut));
    fill(canvas, gfx::Rect{gap.x0 + line_width, gap.y0, gap.x1, gap.y1},
         gleam(theme, light));
  }
}

// --- Tabs ---

void HumanControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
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
  draw_lines(context.canvas, page, shade(theme.paper, factor::line),
             page_side(side));
}

void HumanControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, flags);
}

void HumanControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false, flags);
}

void HumanControlLook::draw_tab_content_frame(DrawContext& context,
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
  constexpr float light = 0.5F;
  constexpr float dark = 0.045F;
  constexpr BorderFlags upper = BorderFlags(Border::left) | Border::top;
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, shade(theme.paper, factor::line), borders);
  gfx::Rect edge = inside;
  draw_lines(context.canvas, edge, shadow(dark), borders & ~upper);
  draw_lines(context.canvas, edge, gleam(theme, light), borders & upper);
  rect = inside;
}

std::optional<gfx::Color> HumanControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void HumanControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                   const gfx::Color& /*base*/,
                                   BorderStyle border_style,
                                   ControlStateFlags /*flags*/,
                                   BorderFlags borders) const {
  if (border_style != BorderStyle::none) {
    draw_lines(context.canvas, rect,
               shade(theme_of(context.palette).paper, factor::list_line),
               borders);
  }
}

void HumanControlLook::draw_raised_border(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags /*flags*/,
                                          BorderFlags borders) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    gfx::Rect line = rect;
    draw_lines(context.canvas, line, shade(theme.paper, factor::list_line),
               borders);
  }
  rect = inset_sides(rect, line_width, borders);
}

void HumanControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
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

void HumanControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& base,
                                     layout::Orientation orientation,
                                     ControlStateFlags /*flags*/,
                                     BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  fill(context.canvas, rect, base);
  constexpr int along = 16;
  constexpr int across = 2;
  constexpr float dark = 0.255F;
  const bool level = orientation == layout::Orientation::horizontal;
  draw_dots(context.canvas, theme_of(context.palette), rect,
            level ? across : along, level ? along : across, dark);
}

void HumanControlLook::draw_scroll_view_frame(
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
  const Theme theme = theme_of(context.palette);
  draw_lines(context.canvas, rect,
             shows_focus(flags) ? shade(theme.accent, factor::accent_line)
                                : shade(theme.paper, factor::list_line),
             borders);
}

// --- Scroll bars ---

float HumanControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool HumanControlLook::has_scroll_bar_arrows() const { return true; }

void HumanControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const bool upright = orientation == layout::Orientation::vertical;
  constexpr float lane = 0.82F;
  constexpr float edge = 0.79F;
  const gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
  draw_box(context.canvas, rect, corner_radius,
           {.color = shade(theme.paper, lane)},
           {.color = shade(theme.paper, factor::line)});
  fill(context.canvas,
       strip(inside, upright ? Border::left : Border::top, 0, line_width),
       shade(theme.paper, edge));
  if (flags.has(ControlState::disabled)) {
    // with nothing to scroll the thumb takes all between the buttons, which are
    // as long as the bar is wide
    const float length = upright ? rect.width() : rect.height();
    draw_thumb(context.canvas, theme,
               upright ? rect.inset_by_copy(0, length - line_width)
                       : rect.inset_by_copy(length - line_width, 0),
               flags & ~ControlStateFlags(ControlState::disabled) &
                   ~ControlStateFlags(ControlState::hover),
               orientation, 0, scroll_thumb_end);
  }
}

void HumanControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void HumanControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the groove
}

void HumanControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  // over the lines of the bar, which NewGUI leaves free
  const gfx::Rect button = rect.inset_by_copy(-line_width, -line_width);
  const Theme theme = theme_of(context.palette);
  // they stay as they are while there is nothing to scroll
  const bool off = flags.has(ControlState::disabled);
  const bool pressed = down && !off;
  const bool hot = flags.has(ControlState::hover) && !off;
  const bool upright =
      direction == ArrowDirection::up || direction == ArrowDirection::down;
  // its outer end is the bar's
  const BorderFlags round =
      ngui::look::all_borders & ~BorderFlags(page_side([&] {
        switch (direction) {
          case ArrowDirection::down:
            return Border::bottom;
          case ArrowDirection::left:
            return Border::left;
          case ArrowDirection::right:
            return Border::right;
          default:
            return Border::top;
        }
      }()));
  // lit from the left, or from above
  const float by = pressed ? 0.9F : 1.0F + (hot ? 0.015F : 0.0F);
  constexpr float from = 1.045F;
  constexpr float to = 0.955F;
  gfx::Canvas& canvas = context.canvas;
  const gfx::Rect inside = button.inset_by_copy(line_width, line_width);
  fill_round(canvas, button, corner_radius,
             {.color = shade(theme.paper, factor::line)}, round);
  fill_round(canvas, inside, corner_radius - line_width,
             gradient(inside, shade(theme.paper, from * by),
                      shade(theme.paper, to * by),
                      upright ? layout::Orientation::vertical
                              : layout::Orientation::horizontal),
             round);
  draw_arrow(canvas, button, direction, text_color_of(theme, flags),
             scroll_arrow);
}

void HumanControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags flags,
                                             layout::Orientation orientation,
                                             KnobStyle /*knob_style*/) const {
  if (flags.has(ControlState::disabled) || !has_area(rect)) {
    return;
  }
  // from edge to edge of the bar; NewGUI says that it is on while it is held
  const gfx::Rect thumb = orientation == layout::Orientation::vertical
                              ? rect.inset_by_copy(-line_width, 0)
                              : rect.inset_by_copy(0, -line_width);
  const Theme theme = theme_of(context.palette);
  draw_thumb(context.canvas, theme, thumb, flags, orientation, 0,
             scroll_thumb_end);
}

}  // namespace humanlook::details
