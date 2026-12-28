// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libelementarylook/private/elementary_colors.hpp>
#include <libelementarylook/private/elementary_control_look.hpp>
#include <libelementarylook/private/elementary_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

// The elementary look's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/elementary-look.md.

namespace elementarylook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
constexpr Shade tab_bar_fill{.light = hex(0xF3F3F3), .dark = hex(0x2C2C2C)};
// the shade of the page on the bar, over its last pixels
constexpr float tab_bar_fade = 4;
constexpr Shade tab_bar_end{.light = hex(0xD2D2D2), .dark = hex(0x262626)};
constexpr FaceShade tab_face{
    .first = {.light = hex(0xFFFFFF), .dark = hex(0x3F3F3F)},
    .from = {.light = hex(0xFFFFFF), .dark = hex(0x333333)},
    .to = {.light = hex(0xFFFFFF), .dark = hex(0x333333)}};
constexpr Shade tab_line{.light = hex(0xC2C2C2), .dark = hex(0x212121)};
constexpr Shade tab_hover{.light = hex(0xE6E6E6), .dark = hex(0x2E2E2E)};
// how far a tab lies inside its bar, away from the page and towards it
constexpr float tab_outer_inset = 3;
constexpr float tab_page_inset = 2;

// --- Progress bars ---
constexpr float progress_height = 9;
constexpr float progress_radius = 2;
constexpr float progress_line_factor = 0.8F;
constexpr gfx::Color progress_line = hex(0x191919);  // dark

// --- Separators ---
constexpr Shade separator_line{.light = hex(0xB5B5B5), .dark = hex(0x151515)};
constexpr Shade separator_shade{.light = hex(0xD5D5D5), .dark = hex(0x212121)};

// --- Scroll bars ---
constexpr float bar_width = 14;
constexpr float trough_thickness = 8;
constexpr float trough_end_inset = 3;
constexpr Shade trough_fill{.light = hex(0xD2D2D2), .dark = hex(0x5C5C5C)};
constexpr float thumb_thickness = 4;
constexpr float thumb_edge = 1;  // paler, around the thin thumb
constexpr Shade thumb_edge_fill{.light = hex(0xDBDBDB), .dark = hex(0x505050)};
constexpr float thumb_end_inset = 4;
constexpr float thumb_wide = 10;  // under the mouse
constexpr FaceShade thin_thumb{
    .first = {.light = hex(0x909090), .dark = hex(0xC1C1C1)},
    .from = {.light = hex(0x909090), .dark = hex(0xC1C1C1)},
    .to = {.light = hex(0x737373), .dark = hex(0xBCBCBC)}};
constexpr FaceShade wide_thumb{
    .first = {.light = hex(0x9A9A9A), .dark = hex(0xB0B0B0)},
    .from = {.light = hex(0x9A9A9A), .dark = hex(0xB0B0B0)},
    .to = {.light = hex(0x838383), .dark = hex(0xADADAD)}};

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

// The surface of a tab in its part \a rect of the bar.
gfx::Rect tab_in(const gfx::Rect& rect, Border side) {
  return inset_sides(inset_sides(rect, tab_outer_inset, side), tab_page_inset,
                     page_side(side));
}

// The shade of the page on the last pixels of a tab bar.
void draw_tab_bar_fade(DrawContext& context, const gfx::Rect& bar,
                       Border side) {
  const Border page = page_side(side);
  const float width = std::min({tab_bar_fade, bar.width(), bar.height()});
  // the band at the page, and the gradient's ends across it
  gfx::Rect band = bar;
  gfx::Point from{bar.x0, bar.y0};
  gfx::Point to = from;
  switch (page) {
    case Border::bottom:
      from.y = band.y0 = bar.y1 - width;
      to.y = bar.y1;
      break;
    case Border::top:
      from.y = band.y1 = bar.y0 + width;
      to.y = bar.y0;
      break;
    case Border::left:
      from.x = band.x1 = bar.x0 + width;
      to.x = bar.x0;
      break;
    case Border::right:
      from.x = band.x0 = bar.x1 - width;
      to.x = bar.x1;
      break;
  }
  context.canvas.fill_rect(
      band,
      {.gradient = gfx::LinearGradient{
           .p0 = from,
           .p1 = to,
           .stops = {{{.offset = 0,
                       .color = tab_bar_fill.for_palette(context.palette)},
                      {.offset = 1,
                       .color = tab_bar_end.for_palette(context.palette)}}},
           .count = 2}});
}

// The trough of a scroll bar within the bar \a rect.
void draw_trough(DrawContext& context, const gfx::Rect& rect,
                 layout::Orientation orientation) {
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const gfx::Rect trough =
      band_of(rect.inset_by_copy(horizontal ? trough_end_inset : 0,
                                 horizontal ? 0 : trough_end_inset),
              trough_thickness, orientation);
  if (has_area(trough)) {
    context.canvas.fill_rrect(
        capsule_of(trough),
        {.color = trough_fill.for_palette(context.palette)});
  }
}

}  // namespace

// --- Progress bars ---

void ElementaryControlLook::draw_status_bar(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            const gfx::Color& bar_color,
                                            float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, progress_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const gfx::RRect shape{.rect = bar,
                         .radii = gfx::Radii::uniform(progress_radius)};
  draw_box(canvas, shape, button_face.for_palette(palette),
           border_shade.for_palette(palette));
  // the filled part has a border of its own, over the other one
  gfx::RRect done = shape;
  done.rect.x1 = std::min(progress_position, bar.x1);
  if (!has_area(done.rect)) {
    return;
  }
  const auto lit = [&](float amount) {
    return over(hex(0xFFFFFF, amount), bar_color);
  };
  const bool dark = palette.is_dark();
  const Face face =
      dark ? Face{.first = lit(0.13F), .from = lit(0.07F), .to = lit(0.05F)}
           : Face{.first = lit(0.47F), .from = lit(0.22F), .to = lit(0.1F)};
  draw_box(canvas, done, face,
           dark ? progress_line : darker(bar_color, progress_line_factor));
}

// --- Tabs ---

void ElementaryControlLook::draw_tab_frame(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/,
    BorderStyle /*border_style*/, Border side) const {
  if (!has_area(rect)) {
    return;
  }
  context.canvas.fill_rect(
      rect, {.color = tab_bar_fill.for_palette(context.palette)});
  draw_tab_bar_fade(context, rect, side);
  // the border of the page goes around the bar too, without a line between them
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, frame_shade.for_palette(context.palette),
             ngui::look::all_borders & ~BorderFlags(page_side(side)));
}

void ElementaryControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  const gfx::Rect tab = tab_in(rect, side);
  if (has_area(rect) && has_area(tab)) {
    draw_box(context.canvas,
             {.rect = tab, .radii = gfx::Radii::uniform(corner_radius)},
             tab_face.for_palette(context.palette),
             tab_line.for_palette(context.palette));
  }
}

void ElementaryControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  // only its label, unless the mouse is over it
  const gfx::Rect tab =
      tab_in(rect, side).inset_by_copy(line_width, line_width);
  if (has_area(rect) && has_area(tab) && flags.has(ControlState::hover) &&
      !flags.has(ControlState::disabled)) {
    context.canvas.fill_rrect(
        {.rect = tab, .radii = gfx::Radii::uniform(corner_radius)},
        {.color = tab_hover.for_palette(context.palette)});
  }
}

void ElementaryControlLook::draw_tab_content_frame(DrawContext& context,
                                                   gfx::Rect& rect,
                                                   const gfx::Color& /*base*/,
                                                   BorderFlags borders) const {
  if (has_area(rect)) {
    // The side left open belongs to the bar, whose last row of pixels lies in
    // the rectangle: it stays.
    const gfx::Rect below =
        inset_sides(rect, line_width, ngui::look::all_borders & ~borders);
    context.canvas.save();
    context.canvas.clip_rect(below);
    draw_box(context.canvas, {.rect = rect, .radii = gfx::Radii::uniform(0)},
             plain_face(context.palette.get(ColorRole::panel_background)),
             frame_shade.for_palette(context.palette), borders);
    context.canvas.restore();
  }
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> ElementaryControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void ElementaryControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        BorderStyle border_style,
                                        ControlStateFlags /*flags*/,
                                        BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  draw_lines(context.canvas, rect, frame_shade.for_palette(context.palette),
             borders);
}

void ElementaryControlLook::draw_raised_border(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags borders) const {
  // nothing is raised in the theme: its plain border
  draw_lines(context.canvas, rect, frame_shade.for_palette(context.palette),
             borders);
}

void ElementaryControlLook::draw_group_frame(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             BorderFlags borders) const {
  // square and without a surface; widgets::GroupBox as a separator draws one
  // side
  draw_lines(context.canvas, rect, frame_shade.for_palette(context.palette),
             borders);
}

void ElementaryControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& base,
                                          layout::Orientation orientation,
                                          ControlStateFlags /*flags*/,
                                          BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_rect(rect, {.color = base});
  // two lines across the split view's direction, the second one paler
  const gfx::Paint line{.color = separator_line.for_palette(context.palette)};
  const gfx::Paint shade{.color = separator_shade.for_palette(context.palette)};
  if (orientation == layout::Orientation::horizontal) {
    const float x = std::floor((rect.x0 + rect.x1 - (2 * line_width)) / 2);
    canvas.fill_rect({x, rect.y0, x + line_width, rect.y1}, line);
    canvas.fill_rect({x + line_width, rect.y0, x + (2 * line_width), rect.y1},
                     shade);
  } else {
    const float y = std::floor((rect.y0 + rect.y1 - (2 * line_width)) / 2);
    canvas.fill_rect({rect.x0, y, rect.x1, y + line_width}, line);
    canvas.fill_rect({rect.x0, y + line_width, rect.x1, y + (2 * line_width)},
                     shade);
  }
}

void ElementaryControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  const bool focused =
      flags.has(ControlState::focused) && !flags.has(ControlState::disabled);
  draw_lines(context.canvas, rect,
             focused ? context.palette.get(ColorRole::keyboard_navigation)
                     : frame_shade.for_palette(context.palette),
             borders);
}

// --- Scroll bars ---

float ElementaryControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool ElementaryControlLook::has_scroll_bar_arrows() const { return false; }

void ElementaryControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar: the trough on the window's color, without one if there is
  // nothing to scroll: it would look like a thumb
  if (!has_area(rect)) {
    return;
  }
  context.canvas.fill_rect(
      rect, {.color = context.palette.get(ColorRole::panel_background)});
  if (!flags.has(ControlState::disabled)) {
    draw_trough(context, rect, orientation);
  }
}

void ElementaryControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void ElementaryControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the trough, whose ends only it knows
}

void ElementaryControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool /*down*/) const {
  // only for callers that ask for one: the theme's bars have no buttons
  draw_scroll_bar_background(context, rect, base, flags, orientation);
  draw_arrow_shape(context, rect, base, direction, flags, ngui::look::no_tint);
}

void ElementaryControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation,
    KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const gfx::Rect room = rect.inset_by_copy(horizontal ? thumb_end_inset : 0,
                                            horizontal ? 0 : thumb_end_inset);
  const bool wide = flags.has_any(ControlState::hover | ControlState::clicked);
  const gfx::Rect thumb =
      band_of(room, wide ? thumb_wide : thumb_thickness, orientation);
  if (!has_area(thumb)) {
    return;
  }
  const Palette& palette = context.palette;
  if (!wide) {
    context.canvas.fill_rrect(
        capsule_of(thumb.inset_by_copy(-thumb_edge, -thumb_edge)),
        {.color = thumb_edge_fill.for_palette(palette)});
  }
  draw_face(context.canvas, capsule_of(thumb),
            (wide ? wide_thumb : thin_thumb).for_palette(palette));
}

}  // namespace elementarylook::details
