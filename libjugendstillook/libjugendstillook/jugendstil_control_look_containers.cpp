// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/private/jugendstil_colors.hpp>
#include <libjugendstillook/private/jugendstil_control_look.hpp>
#include <libjugendstillook/private/jugendstil_drawing.hpp>
#include <libjugendstillook/private/jugendstil_tree_drawing.hpp>

#include <liblookcommon/colors.hpp>
#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/path.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace jugendstillook::details {
using lookcommon::draw_lines;
using lookcommon::has_area;
using lookcommon::inset_sides;
using lookcommon::is_hot;
using lookcommon::page_side;

namespace {

// The foot of a tab flares into the page. Rotate the same two shoulders
// for a bar on any of the four sides.
gfx::Path tab_outline(gfx::Rect box, Border side) {
  const bool upright = side == Border::left || side == Border::right;
  const bool reverse = side == Border::right || side == Border::bottom;
  const float height = upright ? box.width() : box.height();
  const float width = upright ? box.height() : box.width();
  const float r = std::min({11.0F, width / 3, height / 2});
  const auto point = [&](float x, float y) {
    const float v = reverse ? height - y : y;
    return upright ? gfx::Point{box.x0 + v, box.y0 + x}
                   : gfx::Point{box.x0 + x, box.y0 + v};
  };
  gfx::Path result;
  result.move_to(point(0, height));
  result.cubic_to(point(r * 0.65F, height - (r * 0.2F)), point(0, 0),
                  point(r, 0));
  result.line_to(point(width - r, 0));
  result.cubic_to(point(width, 0),
                  point(width - (r * 0.65F), height - (r * 0.2F)),
                  point(width, height));
  return result;
}

void tab(DrawContext& context, gfx::Rect rect, Border side,
         ControlStateFlags flags, bool active) {
  const auto& palette = context.palette;
  const auto page = page_side(side);
  const auto sides = ngui::look::all_borders & ~BorderFlags(page);
  rect = inset_sides(rect, 1, sides);
  if (!active) {
    rect = inset_sides(rect, 3, side);
    rect = inset_sides(rect, 1, page);
  }
  if (!has_area(rect)) {
    return;
  }
  const auto paper = palette.get(ColorRole::panel_background);
  const auto plain = mix(paper, palette.get(ColorRole::control_border),
                         is_hot(flags) ? 0.22F : 0.1F);
  const auto face =
      active ? palette.get(ColorRole::list_selected_background) : plain;
  auto& canvas = context.canvas;
  const auto outline = tab_outline(rect, side);
  canvas.fill_path(outline, {.color = face});
  canvas.stroke_path(outline, {.color = palette.get(ColorRole::control_border),
                               .stroke_width = 1.4F});
  const auto inside = inset_sides(rect, 2, sides);
  if (active && has_area(inside)) {
    canvas.stroke_path(
        tab_outline(inside, side),
        {.color = palette.is_dark() ? brass : gold, .stroke_width = 0.85F});
  }
}

// Keep the work bounded even for a very long progress bar.
void garland(gfx::Canvas& canvas, gfx::Rect rect, gfx::Color color) {
  const float length = rect.width();
  if (rect.height() < 6 || length < 16) {
    return;
  }
  const float h = std::min(rect.height() * 0.32F, 5.0F);
  const auto middle = center(rect);
  const float step = std::max(24.0F, length / 64);
  const auto point = [&](float along, float across) {
    return gfx::Point{rect.x0 + along, middle.y + (h * across)};
  };
  gfx::Path vine;
  gfx::Path leaves;
  vine.move_to(point(0, 0));
  for (int i = 0; i < 64; ++i) {
    const float x = static_cast<float>(i) * step;
    if (x >= length) {
      break;
    }
    const auto p = [&](float u, float v) { return point(x + (step * u), v); };
    vine.cubic_to(p(0.35F, -1.7F), p(0.65F, 1.7F), p(1, 0));
    leaves.move_to(p(0.02F, -0.05F));
    leaves.cubic_to(p(0.16F, -0.47F), p(0.18F, 0.2F), p(0.36F, 0.12F));
    leaves.cubic_to(p(0.22F, 0.58F), p(0.13F, 0.12F), p(0.02F, -0.05F));
    leaves.close();
    leaves.move_to(p(0.55F, 0.1F));
    leaves.cubic_to(p(0.68F, 0.49F), p(0.76F, -0.06F), p(0.9F, -0.28F));
    leaves.cubic_to(p(0.74F, -0.33F), p(0.63F, -0.05F), p(0.55F, 0.1F));
    leaves.close();
  }
  canvas.stroke_path(vine, {.color = color, .stroke_width = 0.9F});
  canvas.fill_path(leaves, {.color = color});
}

}  // namespace

void JugendstilControlLook::draw_status_bar(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            const gfx::Color& bar_color,
                                            float position) const {
  if (!has_area(rect)) {
    return;
  }
  const auto track =
      lookcommon::band_of(rect, 16, layout::Orientation::horizontal);
  auto& canvas = context.canvas;
  const auto& palette = context.palette;
  inlay(canvas, lookcommon::capsule_of(track),
        palette.get(ColorRole::control_border), gold,
        palette.get(ColorRole::document_background));
  const auto inside = track.inset_by_copy(2, 2);
  if (!has_area(inside) || !(position > inside.x0)) {
    return;
  }
  auto done = inside;
  done.x1 = std::min(position, inside.x1);
  canvas.save();
  canvas.clip_rrect(lookcommon::capsule_of(inside));
  canvas.clip_rect(done);
  canvas.fill_rect(done, {.color = bar_color});
  garland(canvas, inside, lookcommon::is_light(bar_color) ? pine : gold);
  canvas.restore();
  const float r = track.height() / 2;
  if (r >= 6 && done.width() > r * 2 && inside.x1 - position > r) {
    medallion(canvas, disk({position, center(track).y}, r), true, pine);
  }
}

ngui::look::TabBarLayout JugendstilControlLook::tab_bar() const {
  return {.centered = true};
}

void JugendstilControlLook::draw_tab_frame(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, BorderStyle /*style*/,
    Border side) const {
  if (!has_area(rect)) {
    return;
  }
  auto& canvas = context.canvas;
  const auto trim = metal(context.palette);
  canvas.fill_rect(rect, {.color = base});
  auto band = rect;
  draw_lines(canvas, band, trim, page_side(side));

  // Paint on the strip before the tabs. As the available space narrows,
  // the opaque faces cover the sprays. No room is taken from the labels.
  const bool upright = side == Border::left || side == Border::right;
  const float length = upright ? rect.height() : rect.width();
  const float height = upright ? rect.width() : rect.height();
  if (height < 18 || length < 150) {
    return;
  }
  const auto [x, y] = center(rect);
  for (const bool reverse : {false, true}) {
    const float end = reverse ? length - 7 : 7;
    const gfx::Point point =
        upright ? gfx::Point{x, rect.y0 + end} : gfx::Point{rect.x0 + end, y};
    sprig(canvas,
          {.origin = point,
           .length = std::min(length * 0.1F, 28.0F),
           .height = 14,
           .reverse = reverse,
           .vertical = upright},
          trim, leaf);
    diamond(canvas, point, upright ? 2.4F : 4.5F, upright ? 4.5F : 2.4F, trim);
  }
}

void JugendstilControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  tab(context, rect, side, flags, true);
}

void JugendstilControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  tab(context, rect, side, flags, false);
}

void JugendstilControlLook::draw_tab_content_frame(DrawContext& context,
                                                   gfx::Rect& rect,
                                                   const gfx::Color& /*base*/,
                                                   BorderFlags borders) const {
  const auto page = inset_sides(rect, 1, ngui::look::all_borders & ~borders);
  lookcommon::fill(context.canvas, page,
                   context.palette.get(ColorRole::panel_background));
  draw_lines(context.canvas, rect, metal(context.palette), borders);
}

void JugendstilControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        BorderStyle style,
                                        ControlStateFlags flags,
                                        BorderFlags borders) const {
  if (style != BorderStyle::none) {
    draw_lines(context.canvas, rect,
               lookcommon::shows_focus(flags)
                   ? edge_color(context.palette, flags)
                   : metal(context.palette),
               borders);
  }
}

void JugendstilControlLook::draw_raised_border(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               BorderFlags borders) const {
  draw_lines(context.canvas, rect, edge_color(context.palette, flags), borders);
}

void JugendstilControlLook::draw_group_frame(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             BorderFlags borders) const {
  if (borders != ngui::look::all_borders || !has_area(rect)) {
    draw_lines(context.canvas, rect, metal(context.palette), borders);
    return;
  }
  const auto line = rect.inset_by_copy(0.5F, 0.5F);
  const auto trim = metal(context.palette);
  if (has_area(line)) {
    context.canvas.stroke_rrect({.rect = line, .radii = gfx::Radii::uniform(8)},
                                {.color = trim});
  }
  if (rect.height() >= 24 && rect.width() >= 88) {
    const auto x = center(rect).x;
    const float y = rect.y1 - 1.5F;
    diamond(context.canvas, {x, y}, 7, 1.5F, trim);
    diamond(context.canvas, {x - 10, y}, 2, 1.2F, trim);
    diamond(context.canvas, {x + 10, y}, 2, 1.2F, trim);
  }
  rect.inset_by(1, 1);
}

void JugendstilControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& base,
                                          layout::Orientation orientation,
                                          ControlStateFlags flags,
                                          BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  const bool vertical = orientation == layout::Orientation::horizontal;
  const auto across = vertical ? layout::Orientation::vertical
                               : layout::Orientation::horizontal;
  const auto color = is_hot(flags) ? edge_color(context.palette, flags)
                                   : metal(context.palette);
  context.canvas.fill_rect(rect, {.color = base});
  lookcommon::fill(context.canvas, lookcommon::band_of(rect, 1, across), color);
  diamond(context.canvas, center(rect),
          std::min(rect.width() / 2, vertical ? 2.5F : 6.0F),
          std::min(rect.height() / 2, vertical ? 6.0F : 2.5F), color);
}

void JugendstilControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect, gfx::Rect /*vertical_bar*/,
    gfx::Rect /*horizontal_bar*/, const gfx::Color& base, BorderStyle style,
    ControlStateFlags flags, BorderFlags borders) const {
  draw_border(context, rect, base, style, flags, borders);
}

void JugendstilControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (has_area(rect)) {
    tree::track(context, rect, orientation == layout::Orientation::vertical,
                flags);
  }
}

void JugendstilControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  if (has_area(rect)) {
    tree::scroll_button(context, rect, direction, flags, down);
  }
}

void JugendstilControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation,
    KnobStyle /*knob*/) const {
  if (has_area(rect)) {
    tree::scroll_thumb(context, rect,
                       orientation == layout::Orientation::vertical, flags);
  }
}

}  // namespace jugendstillook::details
