// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboxygenlook/private/oxygen_colors.hpp>
#include <liboxygenlook/private/oxygen_control_look.hpp>
#include <liboxygenlook/private/oxygen_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

// The look Oxygen's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/oxygen-look.md.

namespace oxygenlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
// Where the tabs begin in the bar: the selected one, the others, and the row
// with the light of the page
constexpr float other_drop = 1;
constexpr float page_light = 1;
// what the selected tab leaves free of its part of the bar, for its shadow
constexpr float tab_side_room = 2;
constexpr Shade tab_top{.light = hex(0xE9E7E6), .dark = hex(0x383533)};
constexpr Shade page_top{.light = hex(0xF6F5F5), .dark = hex(0x43403E)};
constexpr Shade page_side_line{.light = hex(0xF5F4F4), .dark = hex(0x423F3D)};
constexpr Shade page_bottom{.light = hex(0xE7E6E6), .dark = hex(0x403C3A)};
constexpr Shade other_tab{.light = hex(0xCAC5C3), .dark = hex(0x282624)};
constexpr Shade other_top{.light = hex(0xC3BDBA), .dark = hex(0x292725)};
constexpr Shade tab_divider{.light = hex(0xBCB5B2), .dark = hex(0x292826)};
// the glow of a tab under the mouse, along the page, from it on
constexpr std::array tab_glow{0.55F, 0.9F, 0.36F, 0.09F};

// --- Groups ---
// the room for the shadow; a pixel less than elsewhere, since NewGUI lets the
// content begin on the line of light otherwise
constexpr float group_room = slab_room - line_width;
constexpr Shade group_light{.light = hex(0xF9F9F9), .dark = hex(0x494442)};

// --- Separators ---
constexpr Shade separator_line{.light = hex(0xC4BEBB), .dark = hex(0x353231)};

// --- Progress bars ---
constexpr float progress_height = 25;  // with the light below it
constexpr float progress_radius = 2.5F;
// the filled part: its middle, its ends above and below, and its edge
constexpr Tint progress_top{
    .own = {.light = hex(0x99CDF1), .dark = hex(0xC79C7D)},
    .light = {.lightness = 1.318F, .saturation = 0.97F},
    .dark = {.lightness = 0.985F, .saturation = 0.436F}};
constexpr Tint progress_middle{
    .own = {.light = hex(0x59ACDB), .dark = hex(0xCC8548)},
    .light = {.lightness = 1.03F, .saturation = 0.823F},
    .dark = {.lightness = 0.839F, .saturation = 0.619F}};
constexpr Tint progress_end{
    .own = {.light = hex(0x9DCFF2), .dark = hex(0xC69E82)},
    .light = {.lightness = 1.334F, .saturation = 0.979F},
    .dark = {.lightness = 0.997F, .saturation = 0.41F}};
constexpr Tint progress_side{
    .own = {.light = hex(0x43ABE7), .dark = hex(0xF69E51)},
    .light = {.lightness = 0.997F, .saturation = 0.989F},
    .dark = {.lightness = 0.994F, .saturation = 0.989F}};
constexpr Tint progress_first{
    .own = {.light = hex(0xC0E1F9), .dark = hex(0xCBA690)},
    .light = {.lightness = 1.475F, .saturation = 1.056F},
    .dark = {.lightness = 1.055F, .saturation = 0.397F}};
constexpr Tint progress_last{
    .own = {.light = hex(0x3890C2), .dark = hex(0xD1833A)},
    .light = {.lightness = 0.836F, .saturation = 0.706F},
    .dark = {.lightness = 0.812F, .saturation = 0.682F}};

// --- Scroll bars ---
constexpr float bar_width = 17;
constexpr float groove_inset = 2;
constexpr float groove_radius = 3.5F;
// between a button and the groove, and between the groove's edge and the thumb
constexpr float groove_gap = 1;
constexpr float thumb_inset = 2;
constexpr float thumb_radius = 2.5F;
constexpr SlabShade thumb_rest{
    .from = {.light = hex(0xE0DDDA), .dark = hex(0x3B3735)},
    .to = {.light = hex(0xCEC9C4), .dark = hex(0x36322F)},
    .top = {.light = hex(0xFAFAFA), .dark = hex(0x544D4A)},
    .side = {.light = hex(0xE7E5E2), .dark = hex(0x46413D)},
    .bottom = {.light = hex(0xE4E1DE), .dark = hex(0x46403D)}};
// the thumb's shadow in the groove, a pixel wide
constexpr Shade thumb_shadow{.light = hex(0x000000, 0.28F),
                             .dark = hex(0x000000, 0.22F)};
constexpr float disabled_groove = 0.7F;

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

// The sides of a tab at \a side of its page: where it begins and ends along the
// bar.
struct TabEnds {
  Border start;
  Border end;
};

TabEnds ends_of(Border side) {
  if (side == Border::left || side == Border::right) {
    return {.start = Border::top, .end = Border::bottom};
  }
  return {.start = Border::left, .end = Border::right};
}

// The part of \a rect whose distance from \a side is \a from to \a to.
gfx::Rect strip_of(const gfx::Rect& rect, Border side, float from, float to) {
  switch (side) {
    case Border::top:
      return {rect.x0, std::min(rect.y0 + from, rect.y1), rect.x1,
              std::min(rect.y0 + to, rect.y1)};
    case Border::bottom:
      return {rect.x0, std::max(rect.y1 - to, rect.y0), rect.x1,
              std::max(rect.y1 - from, rect.y0)};
    case Border::left:
      return {std::min(rect.x0 + from, rect.x1), rect.y0,
              std::min(rect.x0 + to, rect.x1), rect.y1};
    case Border::right:
      return {std::max(rect.x1 - to, rect.x0), rect.y0,
              std::max(rect.x1 - from, rect.x0), rect.y1};
  }
  return rect;
}

void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color) {
  if (has_area(rect)) {
    canvas.fill_rect(rect, {.color = color});
  }
}

// A page, or its part in \a rect: raised, in the window's color.
void draw_page(DrawContext& context, const gfx::Rect& page) {
  const Palette& palette = context.palette;
  const gfx::Color window = palette.get(ColorRole::panel_background);
  const gfx::RRect body{.rect = page,
                        .radii = gfx::Radii::uniform(corner_radius)};
  draw_around(context, body, std::nullopt);
  draw_slab(context.canvas, body,
            {.face = {.from = window, .to = window},
             .shine = {.top = page_top.for_palette(palette),
                       .side = page_side_line.for_palette(palette),
                       .bottom = page_bottom.for_palette(palette)}});
}

// The groove of a scroll bar in \a rect, between its buttons.
gfx::Rect groove_in(const gfx::Rect& rect, layout::Orientation orientation) {
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const float along = std::min(rect.width(), rect.height()) + groove_gap;
  return rect.inset_by_copy(horizontal ? along : groove_inset,
                            horizontal ? groove_inset : along);
}

}  // namespace

// --- Progress bars ---

void OxygenControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        const gfx::Color& bar_color,
                                        float progress_position) const {
  gfx::Rect bar =
      band_of(rect, progress_height, layout::Orientation::horizontal);
  bar.y1 -= line_width;
  if (!has_area(bar)) {
    return;
  }
  const Palette& palette = context.palette;
  draw_groove(context,
              {.rect = bar, .radii = gfx::Radii::uniform(corner_radius)},
              groove_fill.for_palette(palette));
  // the filled part covers the shade of the groove but for its first row
  gfx::Rect done = bar;
  done.y0 += line_width;
  done.x1 = std::min(progress_position, bar.x1);
  if (!has_area(done)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Color middle = progress_middle.of(bar_color, palette);
  const gfx::RRect shape{.rect = done,
                         .radii = gfx::Radii::uniform(progress_radius)};
  draw_slab(canvas, shape,
            {.face = {.from = middle, .to = middle},
             .shine = {.top = progress_first.of(bar_color, palette),
                       .side = progress_side.of(bar_color, palette),
                       .bottom = progress_last.of(bar_color, palette)}});
  const gfx::Rect inside = done.inset_by_copy(line_width, line_width);
  if (has_area(inside)) {
    canvas.fill_rrect(
        {.rect = inside, .radii = inner_radii(shape.radii, line_width)},
        {.gradient = gfx::LinearGradient{
             .p0 = {inside.x0, inside.y0},
             .p1 = {inside.x0, inside.y1},
             .stops = {{{.offset = 0,
                         .color = progress_top.of(bar_color, palette)},
                        {.offset = 0.5F, .color = middle},
                        {.offset = 1,
                         .color = progress_end.of(bar_color, palette)}}},
             .count = 3}});
  }
}

// --- Tabs ---

void OxygenControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags /*flags*/,
                                       BorderFlags /*borders*/,
                                       BorderStyle /*border_style*/,
                                       Border side) const {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  fill(canvas, rect, context.palette.get(ColorRole::panel_background));
  // the page begins in the bar's last row
  constexpr float more_page = 16;
  const Border page = page_side(side);
  const auto [start, end] = ends_of(side);
  const gfx::Rect begin =
      inset_sides(strip_of(rect, page, 0, page_light), -more_page, page);
  const gfx::Rect shown =
      inset_sides(begin, slab_room, BorderFlags(start) | end);
  if (!has_area(shown)) {
    return;
  }
  canvas.save();
  canvas.clip_rect(rect);
  draw_page(context, shown);
  canvas.restore();
}

void OxygenControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t index, std::int32_t /*selected*/, std::int32_t first,
    std::int32_t last) const {
  const auto [start, end] = ends_of(side);
  gfx::Rect tab = inset_sides(rect, slab_room, side);
  tab = inset_sides(tab, index == first ? slab_room : tab_side_room, start);
  tab = inset_sides(tab, tab_side_room, end);
  if (!has_area(rect) || !has_area(tab)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  canvas.save();
  canvas.clip_rect(rect);
  // the shadow lies on the tabs beside it, which go on below it
  const gfx::Rect above_page = inset_sides(rect, page_light, page_side(side));
  const gfx::Rect others =
      inset_sides(above_page, slab_room + other_drop, side);
  const float room = 2 * tab_side_room;
  if (index != first) {
    fill(canvas, strip_of(others, start, 0, room),
         other_tab.for_palette(palette));
  }
  if (index != last) {
    fill(canvas, strip_of(others, end, 0, room),
         other_tab.for_palette(palette));
  }
  // open to the page: its line of light and its shadow end above that
  const BorderFlags sides = BorderFlags(side) | start | end;
  const gfx::RRect body{.rect = tab, .radii = radii_of(corner_radius, sides)};
  canvas.save();
  canvas.clip_rect(above_page);
  draw_around(context, body, std::nullopt);
  canvas.restore();
  const gfx::Color light = page_side_line.for_palette(palette);
  canvas.fill_rrect(body, {.color = light});
  draw_face(canvas,
            {.rect = inset_sides(tab, line_width, sides),
             .radii = inner_radii(body.radii, line_width)},
            {.from = tab_top.for_palette(palette),
             .to = palette.get(ColorRole::panel_background)},
            side);
  canvas.restore();
}

void OxygenControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t index, std::int32_t selected, std::int32_t first,
    std::int32_t last) const {
  const Border page = page_side(side);
  const auto [start, end] = ends_of(side);
  gfx::Rect tab = inset_sides(rect, slab_room + other_drop, side);
  tab = inset_sides(tab, page_light, page);
  tab = inset_sides(tab, index == first ? slab_room : 0, start);
  if (!has_area(rect) || !has_area(tab)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  // round at the bar's ends, where it has a line as above
  BorderFlags sides = side;
  if (index == first) {
    sides = sides | start;
  }
  if (index == last) {
    sides = sides | end;
  }
  const gfx::RRect shape{.rect = tab, .radii = radii_of(corner_radius, sides)};
  canvas.fill_rrect(shape, {.color = other_top.for_palette(palette)});
  if (const gfx::Rect inside = inset_sides(tab, line_width, sides);
      has_area(inside)) {
    canvas.fill_rrect(
        {.rect = inside, .radii = inner_radii(shape.radii, line_width)},
        {.color = other_tab.for_palette(palette)});
  }
  if (index != last && index + 1 != selected) {
    fill(canvas,
         strip_of(inset_sides(tab, line_width, side), end, 0, line_width),
         tab_divider.for_palette(palette));
  }
  if (!flags.has(ControlState::hover) || flags.has(ControlState::disabled)) {
    return;
  }
  const gfx::Color glow = hover_glow.of(accent_of(palette), palette);
  float distance = 0;
  for (const float opacity : tab_glow) {
    fill(canvas, strip_of(tab, page, distance, distance + line_width),
         glow.with_alpha(opacity));
    distance += line_width;
  }
}

void OxygenControlLook::draw_tab_content_frame(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               BorderFlags borders) const {
  const gfx::Rect page = inset_sides(rect, slab_room, borders);
  if (has_area(rect) && has_area(page)) {
    // The side left open belongs to the bar, whose last row of pixels lies in
    // the rectangle: it stays.
    const gfx::Rect below =
        inset_sides(rect, line_width, ngui::look::all_borders & ~borders);
    context.canvas.save();
    context.canvas.clip_rect(below);
    draw_page(context, page);
    context.canvas.restore();
  }
  rect = inset_sides(page, line_width, borders);
}

std::optional<gfx::Color> OxygenControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void OxygenControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    BorderStyle border_style,
                                    ControlStateFlags /*flags*/,
                                    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // around an area its edge is sunk; one side alone separates two areas
  if (borders != ngui::look::all_borders) {
    draw_lines(context.canvas, rect,
               separator_line.for_palette(context.palette), borders);
    return;
  }
  if (has_area(rect)) {
    draw_hole(context.canvas, {.rect = rect, .radii = {}}, frame_hole);
  }
  rect = inset_sides(rect, line_width, borders);
}

void OxygenControlLook::draw_raised_border(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags borders) const {
  // the line of light around what is raised
  draw_lines(context.canvas, rect, page_top.for_palette(context.palette),
             borders);
}

void OxygenControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         BorderFlags borders) const {
  // widgets::GroupBox as a separator draws one side
  if (borders != ngui::look::all_borders) {
    draw_lines(context.canvas, rect,
               separator_line.for_palette(context.palette), borders);
    return;
  }
  const gfx::RRect body{.rect = rect.inset_by_copy(group_room, group_room),
                        .radii = gfx::Radii::uniform(corner_radius)};
  if (has_area(rect) && has_area(body.rect)) {
    // Its light and its shadow vanish towards the bottom. The theme's surface
    // inside is hardly lighter than the window: left out, since NewGUI's views
    // in it have the window's color.
    const Palette& palette = context.palette;
    const auto falling = [&](const gfx::Color& color) {
      return gfx::Paint{
          .gradient = gfx::LinearGradient{
              .p0 = {rect.x0, rect.y0},
              .p1 = {rect.x0, body.rect.y1},
              .stops = {{{.offset = 0, .color = color},
                         {.offset = 0.5F, .color = color},
                         {.offset = 1, .color = color.with_alpha(0)}}},
              .count = 3}};
    };
    constexpr float shadow = 0.2F;
    constexpr float dark_shadow = 0.13F;
    gfx::Canvas& canvas = context.canvas;
    canvas.fill_ring(
        {.rect = inset_sides(body.rect, -line_width,
                             BorderFlags(Border::left) | Border::right),
         .radii = inner_radii(body.radii, -line_width)},
        body, falling(hex(0x000000, palette.is_dark() ? dark_shadow : shadow)));
    if (const gfx::RRect inner{
            .rect = body.rect.inset_by_copy(line_width, line_width),
            .radii = inner_radii(body.radii, line_width)};
        has_area(inner.rect)) {
      canvas.fill_ring(body, inner, falling(group_light.for_palette(palette)));
    }
  }
  rect = rect.inset_by_copy(slab_inset, slab_inset);
}

void OxygenControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& base,
                                      layout::Orientation orientation,
                                      ControlStateFlags /*flags*/,
                                      BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_rect(rect, {.color = base});
  // a line across the split view's direction, with the light beside it
  const gfx::Color line = separator_line.for_palette(context.palette);
  const gfx::Color light = edge_light.for_palette(context.palette);
  if (orientation == layout::Orientation::horizontal) {
    const float x = std::floor((rect.x0 + rect.x1 - line_width) / 2);
    fill(canvas, {x, rect.y0, x + line_width, rect.y1}, line);
    fill(canvas, {x + line_width, rect.y0, x + (2 * line_width), rect.y1},
         light);
  } else {
    const float y = std::floor((rect.y0 + rect.y1 - line_width) / 2);
    fill(canvas, {rect.x0, y, rect.x1, y + line_width}, line);
    fill(canvas, {rect.x0, y + line_width, rect.x1, y + (2 * line_width)},
         light);
  }
}

void OxygenControlLook::draw_scroll_view_frame(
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
  if (focused) {
    const Palette& palette = context.palette;
    draw_lines(context.canvas, rect, focus_glow.of(accent_of(palette), palette),
               borders);
    return;
  }
  if (has_area(rect)) {
    // only the edge itself: the shade inside it would lie on the content
    draw_hole(context.canvas, {.rect = rect, .radii = {}},
              {.top = frame_hole.top,
               .below_top = 0,
               .side = frame_hole.side,
               .beside_side = 0,
               .bottom = frame_hole.bottom},
              borders);
  }
  rect = inset_sides(rect, line_width, borders);
}

// --- Scroll bars ---

float OxygenControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool OxygenControlLook::has_scroll_bar_arrows() const { return true; }

void OxygenControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  const gfx::Color window = palette.get(ColorRole::panel_background);
  context.canvas.fill_rect(rect, {.color = window});
  gfx::Color bottom = groove_fill.for_palette(palette);
  if (flags.has(ControlState::disabled)) {
    bottom = over(bottom.with_alpha(disabled_groove), window);
  }
  draw_groove(context,
              {.rect = groove_in(rect, orientation),
               .radii = gfx::Radii::uniform(groove_radius)},
              bottom);
}

void OxygenControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void OxygenControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the groove, whose ends only it knows
}

void OxygenControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  // an arrow alone; the theme colors it under the mouse
  const Palette& palette = context.palette;
  gfx::Color color = palette.get(ColorRole::panel_text);
  if (flags.has(ControlState::disabled)) {
    color = disabled_text.for_palette(palette);
  } else if (down) {
    color = hover_glow.of(accent_of(palette), palette);
  }
  draw_lit_arrow(context, rect, direction, color,
                 scaled(2 * arrow_half, context.text) / 2);
}

void OxygenControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags,
                                              layout::Orientation orientation,
                                              KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  // inside the edge of the groove, across the bar and at both ends
  const bool horizontal = orientation == layout::Orientation::horizontal;
  constexpr float across = groove_inset + thumb_inset;
  constexpr float along = groove_gap + thumb_inset;
  const gfx::RRect body{.rect = rect.inset_by_copy(horizontal ? along : across,
                                                   horizontal ? across : along),
                        .radii = gfx::Radii::uniform(thumb_radius)};
  if (!has_area(body.rect)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  canvas.save();
  canvas.clip_rect(rect);
  if (flags.has_any(ControlState::hover | ControlState::clicked)) {
    draw_around(context, body, hover_glow.of(accent_of(palette), palette));
  } else {
    canvas.fill_rrect(
        {.rect = body.rect.inset_by_copy(-line_width, -line_width),
         .radii = inner_radii(body.radii, -line_width)},
        {.color = thumb_shadow.for_palette(palette)});
  }
  draw_slab(canvas, body, thumb_rest.for_palette(palette));
  canvas.restore();
}

}  // namespace oxygenlook::details
