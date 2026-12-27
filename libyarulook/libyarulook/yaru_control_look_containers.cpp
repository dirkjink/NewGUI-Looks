// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libyarulook/private/yaru_colors.hpp>
#include <libyarulook/private/yaru_control_look.hpp>
#include <libyarulook/private/yaru_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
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

// The Yaru look's tabs, frames, separators, scroll bars and progress bars.
// All sizes and colors: docs/yaru-measurements.md.

namespace yarulook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

constexpr float progress_thickness = 4;

constexpr float tab_line = 3;
constexpr Shade tab_hover{.light = hex(0xD9D9D9), .dark = hex(0x161616)};

constexpr float group_radius = 12;
constexpr Shade separator{.light = hex(0xD9D9D9), .dark = hex(0x202020)};

// A scroll bar beside its content
constexpr float bar_width = 14;
constexpr float thumb_thickness = 8;
constexpr float thumb_end_inset = 3;
constexpr Shade bar_fill{.light = hex(0xD4D4D4), .dark = hex(0x2A2A2A)};
constexpr Shade thumb_shade{.light = hex(0x898989), .dark = hex(0xA6A6A6)};
constexpr Shade thumb_hover_shade{.light = hex(0x636363),
                                  .dark = hex(0xCECECE)};
// A scroll bar over its content: a thin indicator, the whole bar under the
// mouse
constexpr float indicator_thickness = 3;
constexpr float indicator_inset = 2;
constexpr float indicator_opacity = 0.4F;
constexpr Shade indicator_edge{.light = hex(0xFFFFFF, 0.4F),
                               .dark = hex(0x000000, 0.4F)};
constexpr float overlay_bar_opacity = 0.8F;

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

// A strip \a thickness thick along \a side inside \a rect.
gfx::Rect strip_along(const gfx::Rect& rect, Border side, float thickness) {
  switch (side) {
    case Border::left:
      return {rect.x0, rect.y0, std::min(rect.x0 + thickness, rect.x1),
              rect.y1};
    case Border::right:
      return {std::max(rect.x1 - thickness, rect.x0), rect.y0, rect.x1,
              rect.y1};
    case Border::top:
      return {rect.x0, rect.y0, rect.x1,
              std::min(rect.y0 + thickness, rect.y1)};
    case Border::bottom:
      return {rect.x0, std::max(rect.y1 - thickness, rect.y0), rect.x1,
              rect.y1};
  }
  return rect;
}

gfx::Color thumb_color(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::clicked)) {
    return thumb_pressed_tone.of(accent_of(palette), palette.is_dark());
  }
  return (flags.has(ControlState::hover) ? thumb_hover_shade : thumb_shade)
      .for_palette(palette);
}

}  // namespace

// --- Progress bars ---

void YaruControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      const gfx::Color& bar_color,
                                      float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, progress_thickness, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_rrect(capsule_of(bar),
                    {.color = trough.for_palette(context.palette)});
  gfx::Rect done = bar;
  done.x1 = std::min(progress_position, bar.x1);
  if (!has_area(done)) {
    return;
  }
  canvas.save();
  canvas.clip_rect(done);
  canvas.fill_rrect(capsule_of(bar), {.color = bar_color});
  canvas.restore();
}

// --- Tabs ---

void YaruControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags /*flags*/,
                                     BorderFlags /*borders*/,
                                     BorderStyle border_style,
                                     Border side) const {
  if (!has_area(rect)) {
    return;
  }
  context.canvas.fill_rect(rect,
                           {.color = trough.for_palette(context.palette)});
  // around the whole header, or only towards the page
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, border_shade.for_palette(context.palette),
             border_style == BorderStyle::fancy ? ngui::look::all_borders
                                                : BorderFlags(page_side(side)));
}

void YaruControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  // a line at the page's side; the tab itself stays the header's color
  const gfx::Rect line = strip_along(rect, page_side(side), tab_line);
  if (!has_area(rect) || !has_area(line)) {
    return;
  }
  context.canvas.fill_rect(
      line, {.color = flags.has(ControlState::disabled)
                          ? border_shade.for_palette(context.palette)
                          : accent_of(context.palette)});
}

void YaruControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  if (!has_area(rect) || !flags.has(ControlState::hover) ||
      flags.has(ControlState::disabled)) {
    return;
  }
  context.canvas.fill_rect(rect,
                           {.color = tab_hover.for_palette(context.palette)});
  context.canvas.fill_rect(
      strip_along(rect, page_side(side), tab_line),
      {.color = border_shade.for_palette(context.palette)});
}

void YaruControlLook::draw_tab_content_frame(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             BorderFlags borders) const {
  const gfx::Rect inside =
      inset_sides(rect, line_width, ngui::look::all_borders);
  if (has_area(inside)) {
    // The side left open belongs to the header, whose last row of pixels
    // (its line, or the selected tab's) lies in the rectangle: it stays.
    context.canvas.fill_rect(
        inside, {.color = context.palette.get(ColorRole::document_background)});
  }
  draw_lines(context.canvas, rect, border_shade.for_palette(context.palette),
             borders);
}

std::optional<gfx::Color> YaruControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::document_background);
}

// --- Frames and separators ---

void YaruControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                  const gfx::Color& /*base*/,
                                  BorderStyle border_style,
                                  ControlStateFlags /*flags*/,
                                  BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // a single line is a separator, lighter than the border of a frame
  const bool single = borders == BorderFlags(Border::left) ||
                      borders == BorderFlags(Border::right) ||
                      borders == BorderFlags(Border::top) ||
                      borders == BorderFlags(Border::bottom);
  draw_lines(context.canvas, rect,
             (single ? separator : border_shade).for_palette(context.palette),
             borders);
}

void YaruControlLook::draw_raised_border(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags /*flags*/,
                                         BorderFlags borders) const {
  // nothing is raised in the theme: its plain border
  draw_lines(context.canvas, rect, border_shade.for_palette(context.palette),
             borders);
}

void YaruControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       BorderFlags borders) const {
  if (borders != ngui::look::all_borders) {
    // widgets::GroupBox as a separator draws one side
    draw_lines(context.canvas, rect, separator.for_palette(context.palette),
               borders);
    return;
  }
  const gfx::Rect inner = inset_sides(rect, line_width, borders);
  if (has_area(rect) && has_area(inner)) {
    context.canvas.fill_ring(
        {.rect = rect, .radii = gfx::Radii::uniform(group_radius)},
        {.rect = inner,
         .radii = gfx::Radii::uniform(group_radius - line_width)},
        {.color = border_shade.for_palette(context.palette)});
  }
  rect = inner;
}

void YaruControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& base,
                                    layout::Orientation orientation,
                                    ControlStateFlags /*flags*/,
                                    BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_rect(rect, {.color = base});
  // a line across the split view's direction
  const gfx::Paint line{.color = border_shade.for_palette(context.palette)};
  if (orientation == layout::Orientation::horizontal) {
    const float x = std::floor((rect.x0 + rect.x1 - line_width) / 2);
    canvas.fill_rect({x, rect.y0, x + line_width, rect.y1}, line);
  } else {
    const float y = std::floor((rect.y0 + rect.y1 - line_width) / 2);
    canvas.fill_rect({rect.x0, y, rect.x1, y + line_width}, line);
  }
}

void YaruControlLook::draw_scroll_view_frame(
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
                     : border_shade.for_palette(context.palette),
             borders);
}

// --- Scroll bars ---

float YaruControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool YaruControlLook::has_scroll_bar_arrows() const { return false; }

bool YaruControlLook::scroll_bars_overlay() const { return true; }

void YaruControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation orientation) const {
  // the whole bar; its line lies towards the content
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  context.canvas.fill_rect(rect, {.color = bar_fill.for_palette(palette)});
  draw_lines(context.canvas, rect, border_shade.for_palette(palette),
             orientation == layout::Orientation::horizontal ? Border::top
                                                            : Border::left);
}

void YaruControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void YaruControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  if (has_area(rect)) {
    context.canvas.fill_rect(rect,
                             {.color = bar_fill.for_palette(context.palette)});
  }
}

void YaruControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool /*down*/) const {
  // only for callers that ask for one: the theme's bars have no buttons
  draw_scroll_bar_background(context, rect, base, flags, orientation);
  draw_arrow_shape(context, rect, base, direction, flags, ngui::look::no_tint);
}

void YaruControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags,
                                            layout::Orientation orientation,
                                            KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const gfx::Rect room = rect.inset_by_copy(horizontal ? thumb_end_inset : 0,
                                            horizontal ? 0 : thumb_end_inset);
  // under a thumb without room for its insets lies the bar's own color
  context.canvas.fill_rect(rect,
                           {.color = bar_fill.for_palette(context.palette)});
  const gfx::Rect thumb = band_of(room, thumb_thickness, orientation);
  if (has_area(thumb)) {
    context.canvas.fill_rrect(capsule_of(thumb),
                              {.color = thumb_color(context.palette, flags)});
  }
}

void YaruControlLook::draw_overlay_scroll_bar(DrawContext& context,
                                              gfx::Rect bar, gfx::Rect thumb,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags,
                                              layout::Orientation orientation,
                                              float opacity) const {
  if (!(opacity > 0) || !has_area(bar) || !thumb.is_finite()) {
    return;
  }
  const float shown = std::min(opacity, 1.0F);
  const auto faded = [shown](const gfx::Color& color) {
    return color.with_alpha(color.a * shown);
  };
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const gfx::Rect along = horizontal
                              ? gfx::Rect{thumb.x0 + thumb_end_inset, bar.y0,
                                          thumb.x1 - thumb_end_inset, bar.y1}
                              : gfx::Rect{bar.x0, thumb.y0 + thumb_end_inset,
                                          bar.x1, thumb.y1 - thumb_end_inset};

  if (flags.has_any(ControlState::hover | ControlState::clicked)) {
    canvas.fill_rect(bar,
                     {.color = faded(bar_fill.for_palette(palette).with_alpha(
                          overlay_bar_opacity))});
    gfx::Rect inside = bar;
    draw_lines(canvas, inside, faded(border_shade.for_palette(palette)),
               horizontal ? Border::top : Border::left);
    const gfx::Rect knob = band_of(
        horizontal ? gfx::Rect{along.x0, inside.y0, along.x1, inside.y1}
                   : gfx::Rect{inside.x0, along.y0, inside.x1, along.y1},
        thumb_thickness, orientation);
    if (has_area(knob)) {
      canvas.fill_rrect(capsule_of(knob),
                        {.color = faded(thumb_color(palette, flags))});
    }
    return;
  }

  // at the bar's far side, with an edge that shows on any content
  const gfx::Rect line =
      horizontal
          ? gfx::Rect{along.x0, bar.y1 - indicator_inset - indicator_thickness,
                      along.x1, bar.y1 - indicator_inset}
          : gfx::Rect{bar.x1 - indicator_inset - indicator_thickness, along.y0,
                      bar.x1 - indicator_inset, along.y1};
  if (!has_area(line)) {
    return;
  }
  canvas.fill_ring(capsule_of(line.inset_by_copy(-line_width, -line_width)),
                   capsule_of(line),
                   {.color = faded(indicator_edge.for_palette(palette))});
  canvas.fill_rrect(
      capsule_of(line),
      {.color = faded(
           palette.get(ColorRole::panel_text).with_alpha(indicator_opacity))});
}

}  // namespace yarulook::details
