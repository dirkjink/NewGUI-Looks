// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libdeepinlook/private/deepin_drawing.hpp>

#include <libdeepinlook/private/deepin_colors.hpp>
#include <libdeepinlook/private/deepin_control_look.hpp>

#include <liblookcommon/arrows.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace deepinlook::details {

using lookcommon::draw_rounded_arrow;
namespace {

// The font measured with: 10.5 pt at 96 dpi
constexpr float theme_font_size = 10.5F * 96 / 72;

// The middle of the check mark's line in a box of mark_size
constexpr auto check_points =
    std::to_array<gfx::Point>({{4.1F, 8.1F}, {7.35F, 11.2F}, {16.1F, 0.1F}});
constexpr float check_stroke = 2.9F;

// The height of an arrow for its base, and the width of the line that rounds
// its corners
constexpr float arrow_height = 0.6F;
constexpr float arrow_rounding = 1;

// What a disabled accent keeps of its color, and the text on it
constexpr float disabled_light = 0.4F;
constexpr float disabled_dark = 0.3F;
constexpr Shade on_disabled{.light = hex(0xFAFAFA), .dark = hex(0x626366)};

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

gfx::Color accent_of(const Palette& palette) {
  return palette.get(ngui::look::ColorRole::status_bar);
}

gfx::Color faded(const Palette& palette, const gfx::Color& color) {
  return over(
      color.with_alpha(palette.is_dark() ? disabled_dark : disabled_light),
      palette.get(ngui::look::ColorRole::panel_background));
}

gfx::Color faded_text(const Palette& palette) {
  return on_disabled.for_palette(palette);
}

gfx::RRect capsule_of(const gfx::Rect& rect) {
  const float radius =
      std::max(0.0F, std::min(rect.width(), rect.height()) / 2);
  return {.rect = rect, .radii = gfx::Radii::uniform(radius)};
}

Face FaceShade::for_palette(const Palette& palette) const {
  return {.from = from.for_palette(palette), .to = to.for_palette(palette)};
}

Face FaceTones::for_palette(const Palette& palette) const {
  const gfx::Color accent = accent_of(palette);
  return {.from = from.of(accent, palette), .to = to.of(accent, palette)};
}

gfx::Paint falling_paint(const gfx::Rect& rect, const Face& face) {
  if (face.from == face.to) {
    return {.color = face.from};
  }
  return {.gradient =
              gfx::LinearGradient{.p0 = {rect.x0, rect.y0},
                                  .p1 = {rect.x0, rect.y1},
                                  .stops = {{{.offset = 0, .color = face.from},
                                             {.offset = 1, .color = face.to}}},
                                  .count = 2}};
}

void draw_face(gfx::Canvas& canvas, const gfx::RRect& shape, const Face& face) {
  if (has_area(shape.rect)) {
    canvas.fill_rrect(shape, falling_paint(shape.rect, face));
  }
}

void draw_box(gfx::Canvas& canvas, const gfx::RRect& shape, const Face& face,
              const gfx::Color& veil, BorderFlags borders) {
  // the border's color below all of it: a ring beside the surface would leave
  // a seam
  draw_face(canvas, shape,
            {.from = over(veil, face.from), .to = over(veil, face.to)});
  draw_face(canvas,
            {.rect = inset_sides(shape.rect, line_width, borders),
             .radii = inner_radii(shape.radii, line_width)},
            face);
}

void draw_focused(gfx::Canvas& canvas, const Palette& palette,
                  const gfx::RRect& shape, const gfx::Color& ring,
                  const std::optional<Face>& face) {
  if (!has_area(shape.rect)) {
    return;
  }
  const auto inner = [&shape](float by) {
    return gfx::RRect{.rect = shape.rect.inset_by_copy(by, by),
                      .radii = inner_radii(shape.radii, by)};
  };
  const gfx::RRect gap = inner(ring_width);
  if (!has_area(gap.rect)) {
    draw_face(canvas, shape, plain_face(ring));
    return;
  }
  canvas.fill_ring(shape, gap, {.color = ring});
  if (face.has_value()) {
    draw_face(
        canvas, gap,
        plain_face(palette.get(ngui::look::ColorRole::document_background)));
    draw_face(canvas, inner(focus_inset), *face);
  }
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float half) {
  draw_rounded_arrow(
      canvas, rect, direction, color,
      {.half = half, .height = arrow_height, .rounding = arrow_rounding});
}

void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color) {
  const float unit = box.width() / mark_size;
  if (!has_area(box) || !(unit > 0)) {
    return;
  }
  std::array<gfx::Point, check_points.size()> points{};
  std::ranges::transform(
      check_points, points.begin(), [&](const gfx::Point& point) {
        return gfx::Point{box.x0 + (point.x * unit), box.y0 + (point.y * unit)};
      });
  canvas.stroke_polyline(points, false,
                         {.color = color,
                          .stroke_width = check_stroke * unit,
                          .cap = gfx::Paint::Cap::round,
                          .join = gfx::Paint::Join::round});
}

}  // namespace deepinlook::details
