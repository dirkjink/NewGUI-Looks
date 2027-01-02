// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/private/jugendstil_colors.hpp>
#include <libjugendstillook/private/jugendstil_drawing.hpp>
#include <libjugendstillook/private/jugendstil_klatschmohn.hpp>
#include <libjugendstillook/private/jugendstil_window_decorator.hpp>

#include <liblookcommon/drawing.hpp>
#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/display_list.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/path.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/window_decorator.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

namespace jugendstillook::details {
namespace {
using Region = ngui::look::WindowDecorator::Region;
using poppy_art::Part;

// Klatschmohn.svg has a 1960 by 800 viewBox. Its three heads have a
// common baseline and stay put even when a window disallows one action.
constexpr float scale = 1.0F / 20;
constexpr float width = 1960 * scale;
constexpr float height = 800 * scale;
constexpr float right_gap = 2;

struct Flower {
  Region action;
  Part part;
  gfx::Point center;
  float radius;
};

constexpr std::array flowers{Flower{.action = Region::minimize_button,
                                    .part = Part::profile,
                                    .center = {18, 16},
                                    .radius = 13},
                             Flower{.action = Region::zoom_button,
                                    .part = Part::bloom,
                                    .center = {54, 16},
                                    .radius = 14},
                             Flower{.action = Region::close_button,
                                    .part = Part::bud,
                                    .center = {84, 16},
                                    .radius = 12}};

enum class Tone : std::uint8_t { normal, quiet, hover, pressed };

gfx::Color tint(std::uint32_t rgb, Tone tone) {
  const auto color = hex(rgb);
  switch (tone) {
    case Tone::quiet:
      return mix(color, hex(0x9B9E85), 0.65F);
    case Tone::hover:
      return mix(color, ivory, 0.23F);
    case Tone::pressed:
      return mix(color, night, 0.30F);
    case Tone::normal:
      return color;
  }
  return color;
}

// The generated table stores the points of each path in drawing order.
void read_path(gfx::Path& path, const poppy_art::Shape& shape,
               std::size_t& next) {
  const auto point = [&next]() {
    constexpr float unit = scale / 16;
    const auto x = static_cast<float>(poppy_art::coordinates.at(next++));
    const auto y = static_cast<float>(poppy_art::coordinates.at(next++));
    return gfx::Point{x * unit, y * unit};
  };
  path.clear();
  for (const char verb : shape.verbs) {
    switch (verb) {
      case 'M':
        path.move_to(point());
        break;
      case 'L':
        path.line_to(point());
        break;
      case 'C': {
        const auto one = point();
        const auto two = point();
        path.cubic_to(one, two, point());
        break;
      }
      case 'Z':
        path.close();
        break;
      default:
        break;
    }
  }
}

struct Artwork {
  gfx::DisplayListRef outline;
  std::array<gfx::DisplayListRef, 4> layers;
};

// NewGUI retains the curves when it replays a list at the window's scale.
// Record each tone only once. The shape of a flower never changes on hover.
Artwork paint_flowers(Tone tone) {
  constexpr gfx::Rect bounds{0, 0, width, height};
  std::array<gfx::Canvas, 4> layers{gfx::Canvas(bounds), gfx::Canvas(bounds),
                                    gfx::Canvas(bounds), gfx::Canvas(bounds)};
  gfx::Canvas outline(bounds);
  std::size_t next = 0;
  gfx::Path path;
  for (const auto& shape : poppy_art::shapes) {
    read_path(path, shape, next);
    auto& canvas = layers.at(static_cast<std::size_t>(shape.part));
    if (shape.fill != 0) {
      canvas.fill_path(
          path, {.color = tint(shape.fill, tone).with_alpha(shape.opacity)});
    }
    if (shape.stroke != 0) {
      gfx::Paint pen{
          .color = tint(shape.stroke, tone).with_alpha(shape.opacity),
          .stroke_width = shape.width * scale,
          .cap = gfx::Paint::Cap::round,
          .join = gfx::Paint::Join::round};
      canvas.stroke_path(path, pen);
      // A fine gold edge under the drawing separates the leaves and bud
      // from the green title bar without painting over their veins.
      if (tone == Tone::normal && shape.fill != 0) {
        pen.color = gold.with_alpha(0.82F);
        pen.stroke_width += 1.0F;
        outline.stroke_path(path, pen);
      }
    }
  }
  return {.outline = outline.finish(),
          .layers = {layers[0].finish(), layers[1].finish(), layers[2].finish(),
                     layers[3].finish()}};
}

const Artwork& artwork(Tone tone) {
  switch (tone) {
    case Tone::hover: {
      static const auto hot = paint_flowers(Tone::hover);
      return hot;
    }
    case Tone::pressed: {
      static const auto held = paint_flowers(Tone::pressed);
      return held;
    }
    case Tone::quiet: {
      static const auto quiet = paint_flowers(Tone::quiet);
      return quiet;
    }
    case Tone::normal:
      break;
  }
  static const auto normal = paint_flowers(Tone::normal);
  return normal;
}

}  // namespace

float JugendstilWindowDecorator::button_space() const {
  return button_count() == 0 ? 0 : width + right_gap;
}

gfx::Point JugendstilWindowDecorator::poppy_origin() const {
  return {bar_width() - width - right_gap, -(bar_height_ + height) / 2};
}

gfx::Rect JugendstilWindowDecorator::button_rect(Region button) const {
  if (is_enabled(button)) {
    const auto origin = poppy_origin();
    for (const auto& flower : flowers) {
      if (flower.action == button) {
        return disk({origin.x + flower.center.x, origin.y + flower.center.y},
                    flower.radius);
      }
    }
  }
  return {};
}

Region JugendstilWindowDecorator::region_at(gfx::Point where) const {
  const auto region = ShadowFrame::region_at(where);
  if (!is_enabled(region)) {
    return region;
  }
  // NewGUI needs a bounding rectangle for the window system. Only the
  // inscribed circle handles hover, press and release. Its corners drag.
  const auto rect = button_rect(region);
  const auto middle = center(rect);
  const float dx = where.x - middle.x;
  const float dy = where.y - middle.y;
  const float r = rect.width() / 2;
  return (dx * dx) + (dy * dy) < r * r ? region : Region::title_bar;
}

void JugendstilWindowDecorator::draw_buttons(DrawContext& context) const {
  if (button_count() == 0) {
    return;
  }
  const auto origin = poppy_origin();
  auto& canvas = context.canvas;
  const auto& base = artwork(is_focus() ? Tone::normal : Tone::quiet);
  canvas.draw_list(base.outline, origin);
  canvas.draw_list(base.layers.at(static_cast<std::size_t>(Part::stem)),
                   origin);
  for (const auto& flower : flowers) {
    const bool enabled = is_enabled(flower.action);
    const bool held = enabled && is_pressed(flower.action);
    const bool hot = enabled && hover() == flower.action;
    auto tone = enabled && is_focus() ? Tone::normal : Tone::quiet;
    if (hot || held) {
      tone = held ? Tone::pressed : Tone::hover;
      const auto target = button_rect(flower.action);
      canvas.fill_ellipse(target, {.color = held ? night.with_alpha(0.58F)
                                                 : gold.with_alpha(0.25F)});
      canvas.stroke_rrect(
          lookcommon::capsule_of(target),
          {.color = held ? gold : ivory, .stroke_width = held ? 2.0F : 1.0F});
    }
    canvas.draw_list(
        artwork(tone).layers.at(static_cast<std::size_t>(flower.part)), origin);
  }
}
}  // namespace jugendstillook::details
