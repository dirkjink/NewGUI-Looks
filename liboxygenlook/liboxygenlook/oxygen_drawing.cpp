// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboxygenlook/private/oxygen_drawing.hpp>

#include <liboxygenlook/private/oxygen_colors.hpp>
#include <liboxygenlook/private/oxygen_control_look.hpp>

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
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>

namespace oxygenlook::details {

using ngui::look::ControlState;

namespace {

// The font measured with: 10 pt at 96 dpi
constexpr float theme_font_size = 10.0F * 96 / 72;

// The signs in a control of mark_size
constexpr auto check_points =
    std::to_array<gfx::Point>({{7.6F, 12.1F}, {10.6F, 15.4F}, {16, 8.6F}});
constexpr float check_stroke = 2;
constexpr float dash_stroke = 1.4F;
// the dashes of the check mark between on and off: where they lie on its two
// strokes, 0 to 1
struct Dash {
  std::size_t stroke;
  float from;
  float to;
};
constexpr auto check_dashes =
    std::to_array<Dash>({{.stroke = 0, .from = 0, .to = 0.35F},
                         {.stroke = 0, .from = 0.75F, .to = 1},
                         {.stroke = 1, .from = 0.2F, .to = 0.38F},
                         {.stroke = 1, .from = 0.55F, .to = 0.72F},
                         {.stroke = 1, .from = 0.88F, .to = 1}});
constexpr float dot_size = 5;

// An arrow's line, and its height for its length
constexpr float arrow_stroke = 1.7F;
constexpr float arrow_height = 0.55F;

// What lies around a raised control, a pixel wide each, from its surface
// outwards. The shadow is made of three shapes, each lower than its side is
// wide.
constexpr std::array glow_rings{0.9F, 0.36F, 0.09F};
struct Drop {
  float side;
  float down;
  float light;  // the opacity in the light variant
  float dark;
};
constexpr auto drops = std::to_array<Drop>(
    {{.side = 2, .down = 1, .light = 0.04F, .dark = 0.03F},
     {.side = 1, .down = 1, .light = 0.14F, .dark = 0.08F},
     {.side = 0, .down = 1, .light = 0.27F, .dark = 0.13F}});
// the glow inside a sunk control, from its edge inwards
constexpr std::array inner_glow_rings{0.98F, 0.54F, 0.22F, 0.03F};

// The shadow of a window that is not active, by the distance from its shape,
// which lies a pixel lower than the window
constexpr float shadow_drop = 1;
constexpr auto shadow_rings = std::to_array<float>(
    {0.6F,   0.447F, 0.357F, 0.259F, 0.208F, 0.176F, 0.145F, 0.129F,
     0.114F, 0.098F, 0.09F,  0.078F, 0.071F, 0.063F, 0.059F, 0.055F,
     0.047F, 0.043F, 0.039F, 0.035F, 0.031F, 0.027F, 0.024F, 0.02F,
     0.016F, 0.016F, 0.012F, 0.012F, 0.008F, 0.008F, 0.008F, 0.004F,
     0.004F, 0.004F, 0.004F, 0.004F, 0.004F});
constexpr float shadow_core = 0.9F;  // between the window and its shape
// The glow of the active one; near the window its color is lighter
constexpr auto window_glow_rings = std::to_array<float>(
    {0.686F, 0.604F, 0.537F, 0.459F, 0.396F, 0.345F, 0.298F, 0.267F,
     0.231F, 0.204F, 0.18F,  0.153F, 0.133F, 0.114F, 0.098F, 0.082F,
     0.071F, 0.059F, 0.047F, 0.039F, 0.031F, 0.024F, 0.02F,  0.016F,
     0.012F, 0.008F, 0.008F, 0.004F, 0.004F, 0.004F, 0.004F});
constexpr gfx::Color window_glow_near = hex(0x60C6F6);
constexpr gfx::Color window_glow_far = hex(0x54A7F0);
constexpr float window_glow_change = 10;  // the pixels from one to the other

// \a shape grown by \a by on every side; inwards if that is negative.
gfx::RRect grown(const gfx::RRect& shape, float by) {
  return {.rect = shape.rect.inset_by_copy(-by, -by),
          .radii = inner_radii(shape.radii, -by)};
}

// The opacity to add to \a had for \a wanted.
float more(float wanted, float had) {
  return std::max(0.0F, 1 - ((1 - wanted) / (1 - had)));
}

// Fills \a shape but for what is left of it without \a borders.
void fill_edge(gfx::Canvas& canvas, const gfx::RRect& shape,
               BorderFlags borders, const gfx::Color& color) {
  const gfx::RRect inner{.rect = inset_sides(shape.rect, line_width, borders),
                         .radii = inner_radii(shape.radii, line_width)};
  if (has_area(inner.rect)) {
    canvas.fill_ring(shape, inner, {.color = color});
  } else {
    canvas.fill_rrect(shape, {.color = color});
  }
}

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

bool has_area(const gfx::Rect& rect) {
  return rect.is_finite() && !rect.is_empty();
}

gfx::Color accent_of(const Palette& palette) {
  return palette.get(ngui::look::ColorRole::status_bar);
}

gfx::RRect capsule_of(const gfx::Rect& rect) {
  const float radius =
      std::max(0.0F, std::min(rect.width(), rect.height()) / 2);
  return {.rect = rect, .radii = gfx::Radii::uniform(radius)};
}

gfx::Rect band_of(const gfx::Rect& rect, float thickness,
                  layout::Orientation orientation) {
  // on whole pixels: half a pixel would blur both of its edges
  const auto start = [](float from, float to, float thick) {
    return std::max(from, std::floor((from + to - thick) / 2));
  };
  if (orientation == layout::Orientation::horizontal) {
    const float thick = std::min(thickness, rect.height());
    const float y = start(rect.y0, rect.y1, thick);
    return {rect.x0, y, rect.x1, y + thick};
  }
  const float thick = std::min(thickness, rect.width());
  const float x = start(rect.x0, rect.x1, thick);
  return {x, rect.y0, x + thick, rect.y1};
}

gfx::Rect square_in(const gfx::Rect& rect, float side) {
  const float half =
      std::max(0.0F, std::min({side, rect.width(), rect.height()})) / 2;
  const float x = (rect.x0 + rect.x1) / 2;
  const float y = (rect.y0 + rect.y1) / 2;
  return {x - half, y - half, x + half, y + half};
}

gfx::Rect inset_sides(const gfx::Rect& rect, float by, BorderFlags borders) {
  return {rect.x0 + (borders.has(Border::left) ? by : 0),
          rect.y0 + (borders.has(Border::top) ? by : 0),
          rect.x1 - (borders.has(Border::right) ? by : 0),
          rect.y1 - (borders.has(Border::bottom) ? by : 0)};
}

gfx::Radii inner_radii(const gfx::Radii& radii, float by) {
  const auto inner = [by](float radius) { return std::max(0.0F, radius - by); };
  return {.tl = inner(radii.tl),
          .tr = inner(radii.tr),
          .br = inner(radii.br),
          .bl = inner(radii.bl)};
}

void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders) {
  const gfx::Rect inner = inset_sides(rect, line_width, borders);
  if (has_area(rect)) {
    const gfx::Paint paint{.color = color};
    // the horizontal lines from side to side, the vertical ones between
    // them, so that no pixel is drawn twice
    if (borders.has(Border::top)) {
      canvas.fill_rect({rect.x0, rect.y0, rect.x1, rect.y0 + line_width},
                       paint);
    }
    if (borders.has(Border::bottom)) {
      canvas.fill_rect({rect.x0, rect.y1 - line_width, rect.x1, rect.y1},
                       paint);
    }
    if (borders.has(Border::left) && inner.y0 < inner.y1) {
      canvas.fill_rect({rect.x0, inner.y0, rect.x0 + line_width, inner.y1},
                       paint);
    }
    if (borders.has(Border::right) && inner.y0 < inner.y1) {
      canvas.fill_rect({rect.x1 - line_width, inner.y0, rect.x1, inner.y1},
                       paint);
    }
  }
  rect = inner;
}

bool shows_focus(ControlStateFlags flags) {
  return flags.has(ControlState::focused) && !flags.has(ControlState::disabled);
}

Slab SlabShade::for_palette(const Palette& palette) const {
  return {.face = {.from = from.for_palette(palette),
                   .to = to.for_palette(palette),
                   .end = end},
          .shine = {.top = top.for_palette(palette),
                    .side = side.for_palette(palette),
                    .bottom = bottom.for_palette(palette)}};
}

void draw_face(gfx::Canvas& canvas, const gfx::RRect& shape, const Face& face,
               Border side) {
  if (!has_area(shape.rect)) {
    return;
  }
  if (face.from == face.to) {
    canvas.fill_rrect(shape, {.color = face.from});
    return;
  }
  const gfx::Rect& rect = shape.rect;
  gfx::Point start{rect.x0, rect.y0};
  gfx::Point end{rect.x0, rect.y0};
  switch (side) {
    case Border::top:
      end.y += rect.height() * face.end;
      break;
    case Border::bottom:
      start.y = rect.y1;
      end.y = rect.y1 - (rect.height() * face.end);
      break;
    case Border::left:
      end.x += rect.width() * face.end;
      break;
    case Border::right:
      start.x = rect.x1;
      end.x = rect.x1 - (rect.width() * face.end);
      break;
  }
  canvas.fill_rrect(shape, {.gradient = gfx::LinearGradient{
                                .p0 = start,
                                .p1 = end,
                                .stops = {{{.offset = 0, .color = face.from},
                                           {.offset = 1, .color = face.to}}},
                                .count = 2}});
}

void draw_around(DrawContext& context, const gfx::RRect& body,
                 const std::optional<gfx::Color>& glow) {
  if (!has_area(body.rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  if (glow.has_value()) {
    float distance = 0;
    for (const float opacity : glow_rings) {
      canvas.fill_ring(grown(body, distance + line_width),
                       grown(body, distance),
                       {.color = glow->with_alpha(opacity)});
      distance += line_width;
    }
    return;
  }
  const bool dark = context.palette.is_dark();
  for (const Drop& drop : drops) {
    gfx::RRect shape = grown(body, drop.side);
    shape.rect = shape.rect.offset_by_copy(0, drop.down);
    canvas.fill_rrect(shape,
                      {.color = hex(0x000000, dark ? drop.dark : drop.light)});
  }
}

void draw_slab(gfx::Canvas& canvas, const gfx::RRect& body, const Slab& slab,
               BorderFlags borders) {
  if (!has_area(body.rect)) {
    return;
  }
  // the light below all of it: a ring beside the surface would leave a seam
  const Shine& shine = slab.shine;
  canvas.fill_rrect(body, {.color = shine.side});
  const gfx::Rect& rect = body.rect;
  const auto draw_row = [&](Border side, float from, float to,
                            const gfx::Color& color) {
    if (borders.has(side) && color != shine.side) {
      canvas.save();
      canvas.clip_rect({rect.x0, from, rect.x1, to});
      canvas.fill_rrect(body, {.color = color});
      canvas.restore();
    }
  };
  draw_row(Border::top, rect.y0, rect.y0 + line_width, shine.top);
  draw_row(Border::bottom, rect.y1 - line_width, rect.y1, shine.bottom);
  draw_face(canvas,
            {.rect = inset_sides(rect, line_width, borders),
             .radii = inner_radii(body.radii, line_width)},
            slab.face);
}

void draw_hole(gfx::Canvas& canvas, const gfx::RRect& shape, const Hole& hole,
               BorderFlags borders) {
  if (!has_area(shape.rect)) {
    return;
  }
  const auto draw_edge = [&](const gfx::RRect& outline, BorderFlags sides,
                             float opacity) {
    if (const BorderFlags shown = sides & borders;
        opacity > 0 && shown != BorderFlags{} && has_area(outline.rect)) {
      fill_edge(canvas, outline, shown, hex(0x000000, opacity));
    }
  };
  // each time without the sides that are done
  const BorderFlags beside = BorderFlags(Border::left) | Border::right;
  draw_edge(shape, ngui::look::all_borders, hole.bottom);
  draw_edge(shape, beside | Border::top, more(hole.side, hole.bottom));
  draw_edge(shape, Border::top, more(hole.top, hole.side));
  const gfx::RRect inner{.rect = inset_sides(shape.rect, line_width, borders),
                         .radii = inner_radii(shape.radii, line_width)};
  draw_edge(inner, beside | Border::top, hole.beside_side);
  draw_edge(inner, Border::top, more(hole.below_top, hole.beside_side));
}

void draw_inner_glow(gfx::Canvas& canvas, const gfx::RRect& shape,
                     const gfx::Color& glow, BorderFlags borders) {
  gfx::RRect ring = shape;
  for (const float opacity : inner_glow_rings) {
    if (!has_area(ring.rect)) {
      return;
    }
    fill_edge(canvas, ring, borders, glow.with_alpha(opacity));
    ring = {.rect = inset_sides(ring.rect, line_width, borders),
            .radii = inner_radii(ring.radii, line_width)};
  }
}

void draw_groove(DrawContext& context, const gfx::RRect& shape,
                 const gfx::Color& fill, const Hole& hole) {
  if (!has_area(shape.rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_rrect(
      {.rect = shape.rect.offset_by_copy(0, line_width), .radii = shape.radii},
      {.color = edge_light.for_palette(context.palette)});
  canvas.fill_rrect(shape, {.color = fill});
  draw_hole(canvas, shape, hole);
}

gfx::Radii radii_of(float radius, BorderFlags borders) {
  const auto corner = [&](Border one, Border other) {
    return borders.has(one) && borders.has(other) ? radius : 0.0F;
  };
  return {.tl = corner(Border::top, Border::left),
          .tr = corner(Border::top, Border::right),
          .br = corner(Border::bottom, Border::right),
          .bl = corner(Border::bottom, Border::left)};
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float half) {
  const gfx::Rect box = square_in(rect, 2 * half);
  if (!has_area(box)) {
    return;
  }
  const float x = (box.x0 + box.x1) / 2;
  const float y = (box.y0 + box.y1) / 2;
  const float stroke = std::min(arrow_stroke, box.width() / 4);
  const float wide = (box.width() - stroke) / 2;
  const float high = wide * arrow_height;
  std::array<gfx::Point, 3> points{};
  switch (direction) {
    case ArrowDirection::left:
      points = {{{x + high, y - wide}, {x - high, y}, {x + high, y + wide}}};
      break;
    case ArrowDirection::right:
      points = {{{x - high, y - wide}, {x + high, y}, {x - high, y + wide}}};
      break;
    case ArrowDirection::up:
      points = {{{x - wide, y + high}, {x, y - high}, {x + wide, y + high}}};
      break;
    case ArrowDirection::down:
      points = {{{x - wide, y - high}, {x, y + high}, {x + wide, y - high}}};
      break;
    case ArrowDirection::left_up:
      points = {
          {{x - high, y + high}, {x - high, y - high}, {x + high, y - high}}};
      break;
    case ArrowDirection::right_up:
      points = {
          {{x - high, y - high}, {x + high, y - high}, {x + high, y + high}}};
      break;
    case ArrowDirection::right_down:
      points = {
          {{x + high, y - high}, {x + high, y + high}, {x - high, y + high}}};
      break;
    case ArrowDirection::left_down:
      points = {
          {{x + high, y + high}, {x - high, y + high}, {x - high, y - high}}};
      break;
  }
  canvas.stroke_polyline(points, false,
                         {.color = color,
                          .stroke_width = stroke,
                          .cap = gfx::Paint::Cap::round,
                          .join = gfx::Paint::Join::round});
}

void draw_lit_arrow(DrawContext& context, const gfx::Rect& rect,
                    ArrowDirection direction, const gfx::Color& color,
                    float half) {
  if (!has_area(rect)) {
    return;
  }
  draw_arrow(context.canvas, rect.offset_by_copy(0, line_width), direction,
             sign_light.for_palette(context.palette), half);
  draw_arrow(context.canvas, rect, direction, color, half);
}

void draw_sign(gfx::Canvas& canvas, const gfx::Rect& box, Sign sign,
               const gfx::Color& color) {
  const float unit = box.width() / mark_size;
  if (!has_area(box) || !(unit > 0)) {
    return;
  }
  if (sign == Sign::dot) {
    canvas.fill_ellipse(square_in(box, dot_size * unit), {.color = color});
    return;
  }
  std::array<gfx::Point, check_points.size()> points{};
  std::ranges::transform(
      check_points, points.begin(), [&](const gfx::Point& point) {
        return gfx::Point{box.x0 + (point.x * unit), box.y0 + (point.y * unit)};
      });
  if (sign == Sign::check) {
    canvas.stroke_polyline(points, false,
                           {.color = color,
                            .stroke_width = check_stroke * unit,
                            .cap = gfx::Paint::Cap::round,
                            .join = gfx::Paint::Join::round});
    return;
  }
  for (const Dash& dash : check_dashes) {
    const gfx::Point& from = points.at(dash.stroke);
    const gfx::Point& to = points.at(dash.stroke + 1);
    const auto at = [&](float part) {
      return gfx::Point{std::lerp(from.x, to.x, part),
                        std::lerp(from.y, to.y, part)};
    };
    const auto line = std::to_array<gfx::Point>({at(dash.from), at(dash.to)});
    canvas.stroke_polyline(
        line, false, {.color = color, .stroke_width = dash_stroke * unit});
  }
}

void draw_window_shadow(gfx::Canvas& canvas, const gfx::RRect& shape,
                        bool active) {
  if (!has_area(shape.rect)) {
    return;
  }
  const auto draw_rings = [&](const gfx::RRect& around, const auto& rings,
                              const auto& color_at) {
    float distance = 0;
    for (const float opacity : rings) {
      canvas.fill_ring(grown(around, distance + 1), grown(around, distance),
                       {.color = color_at(distance).with_alpha(opacity)});
      distance += 1;
    }
  };
  if (active) {
    draw_rings(shape, window_glow_rings, [](float distance) {
      const float part = std::min(distance / window_glow_change, 1.0F);
      return over(window_glow_far.with_alpha(part), window_glow_near);
    });
    return;
  }
  const gfx::RRect lower{.rect = shape.rect.offset_by_copy(0, shadow_drop),
                         .radii = shape.radii};
  canvas.fill_rrect(lower, {.color = hex(0x000000, shadow_core)});
  draw_rings(lower, shadow_rings, [](float) { return hex(0x000000); });
}

}  // namespace oxygenlook::details
