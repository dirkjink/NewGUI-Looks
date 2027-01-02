// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/private/jugendstil_tree_drawing.hpp>

#include <libjugendstillook/private/jugendstil_colors.hpp>
#include <libjugendstillook/private/jugendstil_control_look.hpp>
#include <libjugendstillook/private/jugendstil_drawing.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/path.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace jugendstillook::details {
namespace tree {
using ngui::look::ControlState;

gfx::Color paper(const Palette& palette) {
  return palette.is_dark() ? palette.get(ColorRole::list_background)
                           : hex(0xFFF9E9);
}

gfx::Color selection(const Palette& palette) {
  const auto color = palette.get(ColorRole::list_selected_background);
  return color == pine ? hex(0x195444) : color;
}

gfx::Color lettering(const Palette& palette, bool selected) {
  if (selected) {
    return palette.get(ColorRole::list_selected_item_text);
  }
  return palette.is_dark() ? ivory : hex(0x163E32);
}

void row_background(DrawContext& ctx, gfx::Rect row, ControlStateFlags flags) {
  const bool selected = flags.has(ControlState::activated);
  if (!selected && !lookcommon::is_hot(flags)) {
    return;
  }
  const auto& palette = ctx.palette;
  const auto hover =
      palette.is_dark() ? mix(paper(palette), gold, 0.18F) : hex(0xF4E3B9);
  const float unit = std::min({1.0F, row.height() / 30, row.width() / 30});
  const auto outer = row.inset_by_copy(0.6F * unit, unit);
  ctx.canvas.fill_rrect({.rect = outer, .radii = gfx::Radii::uniform(8 * unit)},
                        {.color = selected ? selection(palette) : hover});
  if (!selected || unit < 0.3F) {
    return;
  }
  const auto inset = row.inset_by_copy(3 * unit, 3.4F * unit);
  const gfx::RRect line{.rect = inset, .radii = gfx::Radii::uniform(6 * unit)};
  const auto edging = palette.is_dark() ? brass : trim;
  ctx.canvas.stroke_rrect(line, {.color = edging, .stroke_width = 0.95F});
  if (lookcommon::shows_focus(flags)) {
    ctx.canvas.save();
    ctx.canvas.clip_rrect(
        {.rect = inset.inset_by_copy(-1, -1), .radii = line.radii});
    lookcommon::draw_dashed(ctx.canvas, inset, lettering(palette, true),
                            {.length = 3, .period = 7});
    ctx.canvas.restore();
  }
}

void latch(gfx::Canvas& canvas, gfx::Rect rect, bool expanded,
           ControlStateFlags flags) {
  const bool selected = flags.has(ControlState::activated);
  const auto back = selected ? hex(0xFFEBAE) : enamel;
  const auto front = selected ? enamel : hex(0xFFEFBC);
  const auto at = center(rect);
  const float unit = std::min(rect.height(), rect.width()) / 22;
  const auto circle = disk(at, 10.1F * unit);
  canvas.fill_ellipse(circle,
                      {.color = lookcommon::is_pressed(flags) ? brass : back});
  canvas.stroke_rrect(lookcommon::capsule_of(circle),
                      {.color = trim, .stroke_width = 1.5F * unit});
  const auto point = [=](float x, float y) {
    return expanded ? gfx::Point{at.x - (y * unit), at.y + (x * unit)}
                    : gfx::Point{at.x + (x * unit), at.y + (y * unit)};
  };
  gfx::Path arrow;
  arrow.move_to(point(-3.1F, -6));
  arrow.cubic_to(point(-1.57F, -4), point(1.13F, -2), point(5, 0));
  arrow.cubic_to(point(1.13F, 2), point(-1.57F, 4), point(-3.1F, 6));
  arrow.line_to(point(-1.5F, 0));
  arrow.close();
  canvas.fill_path(arrow, {.color = front});
  canvas.stroke_path(arrow, {.color = front,
                             .stroke_width = .9F * unit,
                             .join = gfx::Paint::Join::round});
}

void guide(gfx::Canvas& canvas, gfx::Point origin, float y, float end,
           gfx::Color color, bool terminal, float scale) {
  const float r = std::min({12.06F * scale, end - origin.x, y - origin.y});
  if (r <= 0) {
    return;
  }
  gfx::Path path;
  path.move_to(origin);
  path.line_to({origin.x, y - r});
  path.cubic_to({origin.x, y - (r / 3)}, {origin.x + (r / 3), y},
                {origin.x + r, y});
  path.line_to({end, y});
  canvas.stroke_path(path,
                     {.color = color, .stroke_width = std::max(.85F, scale)});
  if (terminal) {
    const auto at = gfx::Point{end - (6.5F * scale), y};
    diamond(canvas, at, 7.5F * scale, 5 * scale, color);
    canvas.fill_ellipse(disk(at, 1.15F * scale), {.color = ivory});
  }
}
}  // namespace tree

ngui::look::OutlineRowLayout JugendstilControlLook::outline_row(
    const text::TextSystem& text, gfx::Rect row, std::int32_t level,
    ListKind /*kind*/) const {
  if (!lookcommon::has_area(row)) {
    return {};
  }
  const float unit =
      std::min(row.height() / 28, text.font_size(text::FontRole::plain) / 17);
  const float step =
      std::min(34 * unit, std::max(18 * unit, row.width() * .085F));
  const auto x = row.x0 + (static_cast<float>(std::max(0, level)) * step);
  const auto cy = center(row).y;
  // The host uses this same rectangle for hit testing. Reserve the folder
  // together with the arrow on a parent, and keep a narrow outline usable.
  const bool folder = row.width() >= 135 * unit;
  const float right = x + ((folder ? 66.0F : 30.0F) * unit);
  return {.latch = {x + (6 * unit), cy - (14 * unit), right, cy + (14 * unit)},
          .content_left = right};
}
}  // namespace jugendstillook::details
